#include "search.h"
#include "eval.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace arena {

using namespace eval;

namespace {
int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

int mvvLva(const Position& pos, Move m) {
    if (!m.isCapture()) return 0;
    int victim = m.isCastle() ? 0 : typeOf(pos.pieceAt(m.to()));
    if (victim == 0) victim = PAWN; // en passant
    const int attacker = typeOf(pos.pieceAt(m.from()));
    return 100 * victim - attacker;
}
} // namespace

Search::Search(size_t hashMb) { setHash(hashMb); }

Search::~Search() = default;

void Search::setHash(size_t mb) {
    mb = std::clamp<size_t>(mb, 1, 4096);
    size_t entries = (mb * 1024 * 1024) / sizeof(TTEntry);
    size_t size = 1;
    while (size * 2 <= entries) size *= 2;
    tt_.assign(size, TTEntry{});
    ttMask_ = size - 1;
}

void Search::clear() {
    std::fill(tt_.begin(), tt_.end(), TTEntry{});
    std::memset(history_, 0, sizeof(history_));
    std::memset(killers_, 0, sizeof(killers_));
    age_ = 0;
}

void Search::setMultipv(int n) { multipv_ = std::clamp(n, 1, 10); }

void Search::setSkill(int level) {
    skill_ = std::clamp(level, 0, 20);
    if (skill_ >= 20) return;
    int r = skill_ / 3;
    for (auto& e : tt_) {
        if (e.depth > 0) e.depth = uint8_t(std::max(1, e.depth - r / 2));
    }
}

void Search::stop() { stop_.store(true, std::memory_order_relaxed); }

std::vector<Move> Search::extractPv(Position pos, int maxLen) {
    std::vector<Move> pv;
    for (int i = 0; i < maxLen && i < 60; ++i) {
        const TTEntry& e = tt_[pos.hash & ttMask_];
        if (e.key != uint32_t(pos.hash) || e.move.isNull()) break;
        // resolveMove keeps the castling flag, so a 960 castle is not mistaken
        // for a normal king step with the same from/to.
        Move m = pos.resolveMove(e.move);
        if (m.isNull()) break;
        pv.push_back(m);
        pos.makeMove(m);
        if (pos.isRepetition()) break;
    }
    return pv;
}

void Search::updatePv(int ply, Move m) {
    pvTable_[ply][ply] = m;
    for (int i = ply + 1; i < pvLen_[ply + 1] && i < MAX_PLY; ++i) pvTable_[ply][i] = pvTable_[ply + 1][i];
    pvLen_[ply] = std::max(pvLen_[ply + 1], ply + 1);
}

void Search::scoreMoves(Position& pos, MoveList& moves, Move ttMove, int ply) {
    for (Move& m : moves) {
        int score = 0;
        if (!ttMove.isNull() && m == ttMove) score = 1'000'000;
        else if (m.isCapture() || m.isPromo()) score = 100'000 + mvvLva(pos, m) + (m.isPromo() ? 50 : 0);
        else {
            if (m == killers_[ply][0]) score = 90'000;
            else if (m == killers_[ply][1]) score = 80'000;
            else score = history_[pos.stm][m.from()][m.to()];
        }
        m.order = int16_t(std::min(score, 32000));
    }
    std::stable_sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) {
        return a.order > b.order;
    });
}

int Search::probeTT(uint64_t hash, int depth, int alpha, int beta, int ply, Move& ttMove) {
    const TTEntry& e = tt_[hash & ttMask_];
    ttMove = Move();
    if (e.key != uint32_t(hash)) return -INF - 1;
    ttMove = e.move;
    if (e.depth < depth || ply == 0) return -INF - 1;
    int score = e.score;
    if (score > MATE_IN_MAX) score -= ply;
    else if (score < -MATE_IN_MAX) score += ply;
    switch (e.bound) {
    case BOUND_EXACT: return score;
    case BOUND_LOWER: if (score >= beta) return score; break;
    case BOUND_UPPER: if (score <= alpha) return score; break;
    default: break;
    }
    return -INF - 1;
}

void Search::storeTT(uint64_t hash, int depth, int score, Bound bound, Move m, int ply) {
    TTEntry& e = tt_[hash & ttMask_];
    if (e.key == uint32_t(hash) && e.depth > depth + 2 && e.age == age_) return;
    if (score > MATE_IN_MAX) score += ply;
    else if (score < -MATE_IN_MAX) score -= ply;
    e.key = uint32_t(hash);
    e.score = int16_t(std::clamp(score, -MATE, MATE));
    e.depth = uint8_t(std::min(depth, 255));
    e.bound = bound;
    e.age = age_;
    if (!m.isNull() && (bound == BOUND_EXACT || e.move.isNull())) e.move = m;
}

int Search::quiescence(Position& pos, int alpha, int beta, int ply) {
    if ((++nodes_ & 1023) == 0) checkTime();
    if (stop_.load(std::memory_order_relaxed)) return 0;
    if (ply >= MAX_PLY - 1) return evaluate(pos);
    seldepth_ = std::max(seldepth_, ply);

    const bool inCheck = pos.inCheck();
    int best = -INF;
    if (!inCheck) {
        best = evaluate(pos);
        if (best >= beta) return best;
        if (best > alpha) alpha = best;
        // delta pruning margin
        if (best + 120 < alpha) {
            // still look for promotions/captures near the king, keep it simple
        }
    }

    MoveList moves;
    moves.reserve(MAX_MOVES);
    if (inCheck) pos.genMoves(moves);
    else pos.genCaptures(moves);
    if (moves.empty()) return inCheck ? -MATE + ply : best;

    scoreMoves(pos, moves, Move(), ply);
    int legal = 0;
    for (Move m : moves) {
        if (m.isCapture() || m.isPromo()) {
            // delta pruning
            if (!inCheck) {
                int gain = 200;
                if (m.isCapture()) gain += 100 * typeOf(pos.pieceAt(m.to()));
                if (m.isPromo()) gain += 800;
                if (best + gain + 100 < alpha) continue;
            }
        }
        if (!pos.isLegal(m)) continue;
        ++legal;
        pos.makeMove(m);
        int score = -quiescence(pos, -beta, -alpha, ply + 1);
        pos.unmakeMove(m);
        if (stop_.load(std::memory_order_relaxed)) return best;
        if (score > best) {
            best = score;
            if (score > alpha) {
                alpha = score;
                if (score >= beta) return score;
            }
        }
    }
    if (legal == 0 && inCheck) return -MATE + ply;
    return best == -INF ? evaluate(pos) : best;
}

int Search::negamax(Position& pos, int depth, int alpha, int beta, int ply, bool isPv, bool allowNull) {
    if ((++nodes_ & 1023) == 0) checkTime();
    if (stop_.load(std::memory_order_relaxed)) return 0;
    if (nodeLimit_ && nodes_ >= nodeLimit_) { stop_.store(true); return 0; }

    pvLen_[ply] = ply;
    if (ply >= MAX_PLY - 2) return evaluate(pos);

    if (ply > 0) {
        if (pos.isRepetition() || pos.halfmove >= 100) return -contempt_;
        // mate distance pruning
        alpha = std::max(alpha, -MATE + ply);
        beta = std::min(beta, MATE - ply - 1);
        if (alpha >= beta) return alpha;
    }

    const bool inCheck = pos.inCheck();
    if (inCheck && depth < 8) ++depth;

    Move ttMove;
    if (!isPv && ply > 0) {
        int probe = probeTT(pos.hash, depth, alpha, beta, ply, ttMove);
        if (probe != -INF - 1) return probe;
    } else {
        Move ignored;
        probeTT(pos.hash, 0, alpha, beta, ply, ttMove);
    }

    if (depth <= 0) return quiescence(pos, alpha, beta, ply);

    // Null move pruning
    if (allowNull && !isPv && !inCheck && depth >= 3 && beta < MATE_IN_MAX && beta > -MATE_IN_MAX) {
        int nonPawn = 0;
        for (int sq = 0; sq < 128; ++sq) {
            if (!onBoard(sq)) continue;
            int p = pos.board[sq];
            if (p && colorOf(p) == pos.stm && typeOf(p) != PAWN && typeOf(p) != KING) { nonPawn = 1; break; }
        }
        if (nonPawn) {
            int r = 2 + depth / 4;
            pos.makeNull();
            int score = -negamax(pos, depth - 1 - r, -beta, -beta + 1, ply + 1, false, false);
            pos.unmakeNull();
            if (stop_.load(std::memory_order_relaxed)) return 0;
            if (score >= beta) return score > MATE_IN_MAX ? beta : score;
        }
    }

    MoveList moves;
    moves.reserve(MAX_MOVES);
    pos.genMoves(moves);
    scoreMoves(pos, moves, ttMove, ply);

    int best = -INF;
    int bestMoveScore = 0;
    Move bestMove;
    int legal = 0;
    const int originalAlpha = alpha;

    for (int i = 0; i < int(moves.size()); ++i) {
        Move m = moves[i];
        if (!pos.isLegal(m)) continue;
        ++legal;
        const bool quiet = !m.isCapture() && !m.isPromo();
        pos.makeMove(m);
        int score;
        int reduction = 0;
        if (quiet && depth >= 3 && legal > 3 && !inCheck && !isPv) {
            reduction = 1 + (legal > 8 ? 1 : 0) + (depth > 6 ? 1 : 0);
            reduction = std::min(reduction, depth - 2);
        }
        if (legal == 1) {
            score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, isPv, true);
        } else {
            score = -negamax(pos, depth - 1 - reduction, -alpha - 1, -alpha, ply + 1, false, true);
            if (score > alpha && reduction > 0)
                score = -negamax(pos, depth - 1, -alpha - 1, -alpha, ply + 1, false, true);
            if (score > alpha && score < beta)
                score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, isPv, true);
        }
        pos.unmakeMove(m);
        if (stop_.load(std::memory_order_relaxed)) return best > -INF ? best : 0;

        if (score > best) {
            best = score;
            bestMove = m;
            bestMoveScore = score;
            if (score > alpha) {
                alpha = score;
                if (isPv) updatePv(ply, m);
                if (score >= beta) {
                    if (quiet) {
                        if (killers_[ply][0] != m) {
                            killers_[ply][1] = killers_[ply][0];
                            killers_[ply][0] = m;
                        }
                        history_[pos.stm][m.from()][m.to()] += depth * depth;
                    }
                    storeTT(pos.hash, depth, score, BOUND_LOWER, m, ply);
                    return score;
                }
            }
        }
    }

    if (legal == 0) return inCheck ? -MATE + ply : DRAW;
    (void)bestMoveScore;
    storeTT(pos.hash, depth, best, best > originalAlpha ? BOUND_EXACT : BOUND_UPPER, bestMove, ply);
    return best;
}

void Search::checkTime() {
    if (stop_.load(std::memory_order_relaxed)) return;
    if (nodeLimit_ && nodes_ >= nodeLimit_) { stop_.store(true); return; }
    if (!useTime_) return;
    const int64_t elapsed = nowMs() - startTime_;
    if (elapsed >= hardLimit_) stop_.store(true);
}

void Search::report(int depth, int alpha, int beta, const std::vector<SearchLine>& lines, int elapsed) {
    InfoCallback* cb = nullptr;
    (void)cb;
    (void)alpha; (void)beta;
    (void)depth; (void)lines; (void)elapsed;
}

Move Search::search(Position& pos, const SearchLimits& limits, const InfoCallback& cb) {
    stop_.store(false);
    nodes_ = 0;
    seldepth_ = 0;
    nodeLimit_ = limits.nodes > 0 ? uint64_t(limits.nodes) : 0;
    lastHash_ = pos.hash;
    for (auto& e : tt_) if (e.age != age_) { /* lazy aging */ }
    ++age_;
    std::memset(pvLen_, 0, sizeof(pvLen_));
    std::memset(killers_, 0, sizeof(killers_));

    startTime_ = nowMs();
    useTime_ = false;

    int maxDepth = limits.depth > 0 ? limits.depth : 96;
    if (limits.movetime > 0) {
        softLimit_ = limits.movetime;
        hardLimit_ = limits.movetime;
        useTime_ = true;
    } else if (limits.wtime > 0 || limits.btime > 0) {
        int time = pos.stm == WHITE ? limits.wtime : limits.btime;
        int inc = pos.stm == WHITE ? limits.winc : limits.binc;
        int moves = limits.movestogo > 0 ? limits.movestogo : 32;
        int64_t alloc = int64_t(time) / std::max(1, moves) + int64_t(inc) * 3 / 4;
        alloc = std::max<int64_t>(alloc, int64_t(10));
        softLimit_ = alloc;
        hardLimit_ = std::min<int64_t>(alloc * 5, std::max<int64_t>(time - 30, 20));
        useTime_ = true;
    } else if (!limits.infinite) {
        softLimit_ = 4000;
        hardLimit_ = 8000;
        useTime_ = true;
    }
    if (limits.infinite) useTime_ = false;

    if (skill_ < 20) {
        // Small engines: fewer nodes and slight randomization at root.
        if (useTime_) {
            hardLimit_ = std::max<int64_t>(hardLimit_ * (skill_ + 4) / 24, 20);
            softLimit_ = std::max<int64_t>(softLimit_ * (skill_ + 4) / 24, 15);
        } else {
            maxDepth = std::max(1, maxDepth * (skill_ + 4) / 24);
        }
    }

    MoveList rootMoves;
    rootMoves.reserve(MAX_MOVES);
    if (!limits.searchMoves.empty()) {
        for (Move m : limits.searchMoves) if (pos.isLegal(m)) rootMoves.push_back(m);
    }
    if (rootMoves.empty()) {
        MoveList all;
        all.reserve(MAX_MOVES);
        pos.genMoves(all);
        for (Move m : all) if (pos.isLegal(m)) rootMoves.push_back(m);
    }
    if (rootMoves.empty()) return Move();
    MoveList filtered = rootMoves;
    if (multipv_ > 1) rootMoves = filtered;

    // random shuffle for low skill
    if (skill_ < 428 && skill_ < 20) {
        std::mt19937 rng{uint32_t(nodes_ ^ pos.hash ^ uint64_t(nowMs()))};
        std::shuffle(rootMoves.begin(), rootMoves.end(), rng);
    }

    Move bestOverall = rootMoves.front();
    std::vector<Move> previousBest;
    std::vector<std::vector<SearchLine>> history;

    const int pvCount = std::min<int>(multipv_, int(rootMoves.size()));

    for (int depth = 1; depth <= maxDepth; ++depth) {
        if (stop_.load(std::memory_order_relaxed)) break;
        std::vector<SearchLine> lines;
        std::vector<Move> excluded;

        for (int pvIdx = 1; pvIdx <= pvCount; ++pvIdx) {
            int alpha = -INF, beta = INF;
            int bestScore = -INF;
            Move bestMove;
            bool any = false;
            pvLen_[0] = 0;

            for (Move m : rootMoves) {
                if (std::find(excluded.begin(), excluded.end(), m) != excluded.end()) continue;
                if (stop_.load(std::memory_order_relaxed)) break;
                pos.makeMove(m);
                int score;
                if (!any) {
                    score = -negamax(pos, depth - 1, -beta, -alpha, 1, true, true);
                } else {
                    score = -negamax(pos, depth - 1, -alpha - 1, -alpha, 1, false, true);
                    if (score > alpha) score = -negamax(pos, depth - 1, -beta, -alpha, 1, true, true);
                }
                pos.unmakeMove(m);
                if (stop_.load(std::memory_order_relaxed) && !any) break;
                any = true;
                if (score > bestScore) {
                    bestScore = score;
                    bestMove = m;
                    if (score > alpha) {
                        alpha = score;
                        pvTable_[0][0] = m;
                        for (int i = 1; i < pvLen_[1]; ++i) pvTable_[0][i] = pvTable_[1][i];
                        pvLen_[0] = std::max(1, pvLen_[1]);
                    }
                }
            }
            if (!any) break;
            storeTT(pos.hash, depth, bestScore, BOUND_EXACT, bestMove, 0);
            SearchLine line;
            line.multipv = pvIdx;
            line.score = bestScore;
            line.mate = std::abs(bestScore) > MATE_IN_MAX;
            line.pv = extractPv(pos, depth);
            if (line.pv.empty()) line.pv.push_back(bestMove);
            lines.push_back(line);
            excluded.push_back(bestMove);
            if (pvIdx == 1) bestOverall = bestMove;
        }

        if (lines.empty()) break;
        if (lines.front().mate) {
            // exact mate found
        }

        // Report
        if (cb) {
            SearchInfo info;
            info.depth = depth;
            info.seldepth = seldepth_;
            info.nodes = nodes_;
            const int64_t elapsed = std::max<int64_t>(1, nowMs() - startTime_);
            info.timeMs = int(elapsed);
            info.hashfull = 0;
            int used = 0;
            for (size_t i = 0; i < std::min<size_t>(1000, tt_.size()); ++i) if (tt_[i].key) ++used;
            info.hashfull = used;
            info.lines = lines;
            cb(info);
        }

        if (getenv("ARENA_DEBUG_SEARCH"))
            fprintf(stderr, "dbg depth=%d stop=%d useTime=%d soft=%lld elapsed=%lld lines=%d\n", depth, int(stop_.load()), int(useTime_), (long long)softLimit_, (long long)(nowMs() - startTime_), int(lines.size()));
        if (skill_ < 20 && depth >= maxDepth) break;
        if (useTime_ && nowMs() - startTime_ >= softLimit_) break;
        if (std::abs(lines.front().score) > MATE_IN_MAX && depth > 2) break;
        if (stop_.load(std::memory_order_relaxed)) break;
    }

    if (skill_ < 20 && skill_ < 12 && !stop_.load() && nodes_ > 0) {
        // Play a slightly worse move sometimes.
        std::mt19937 rng{uint32_t(nowMs())};
        std::uniform_int_distribution<int> pick(0, 9);
        if (pick(rng) < (12 - skill_) / 2) {
            MoveList all;
            all.reserve(MAX_MOVES);
            pos.genMoves(all);
            MoveList legal;
            for (Move m : all) if (pos.isLegal(m)) legal.push_back(m);
            if (!legal.empty()) bestOverall = legal[rng() % legal.size()];
        }
    }
    return bestOverall;
}

uint64_t Search::perft(Position& pos, int depth) {
    if (depth == 0) return 1;
    MoveList moves;
    moves.reserve(MAX_MOVES);
    pos.genMoves(moves);
    uint64_t n = 0;
    for (Move m : moves) {
        if (!pos.isLegal(m)) continue;
        pos.makeMove(m);
        n += perft(pos, depth - 1);
        pos.unmakeMove(m);
    }
    return n;
}

} // namespace arena
