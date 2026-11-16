#include "chess.h"

#include <cctype>
#include <sstream>
#include <random>

namespace arena {

const Tables tbl;

namespace zob {
uint64_t pieces[2][8][128];
uint64_t castling[16];
uint64_t epFile[8];
uint64_t side;

static uint64_t splitmix(uint64_t& x) {
    uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void init() {
    uint64_t seed = 0x1234567890ABCDEFULL;
    for (int c = 0; c < 2; ++c)
        for (int t = 0; t < 8; ++t)
            for (int s = 0; s < 128; ++s) pieces[c][t][s] = splitmix(seed);
    for (int i = 0; i < 16; ++i) castling[i] = splitmix(seed);
    for (int i = 0; i < 8; ++i) epFile[i] = splitmix(seed);
    side = splitmix(seed);
}
} // namespace zob

void Position::clear() {
    std::memset(board, 0, sizeof(board));
    stm = WHITE;
    castling = 0;
    ep = -1;
    halfmove = 0;
    fullmove = 1;
    kingSq[0] = kingSq[1] = -1;
    hash = 0;
    history.clear();
    undo.clear();
    chess960 = false;
    castleRook[WHITE][0] = castleRook[WHITE][1] = -1;
    castleRook[BLACK][0] = castleRook[BLACK][1] = -1;
}

void Position::setStartPos() {
    setFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

static std::string chess960BackRank(int index) {
    char rnk[8] = {};
    int n = index;
    rnk[1 + 2 * (n % 4)] = 'B'; n /= 4;
    rnk[2 * (n % 4)] = 'B'; n /= 4;
    int q = n % 6; n /= 6;
    int placed = 0;
    for (int i = 0; i < 8; ++i) if (!rnk[i]) { if (placed == q) { rnk[i] = 'Q'; break; } ++placed; }
    static const int k1[10] = {0,0,0,0,1,1,1,2,2,3};
    static const int k2[10] = {1,2,3,4,2,3,4,3,4,4};
    int rem[5], rn = 0;
    for (int i = 0; i < 8; ++i) if (!rnk[i]) rem[rn++] = i;
    rnk[rem[k1[n]]] = 'N'; rnk[rem[k2[n]]] = 'N';
    int rem2[3], rn2 = 0;
    for (int i = 0; i < 8; ++i) if (!rnk[i]) rem2[rn2++] = i;
    rnk[rem2[0]] = 'R'; rnk[rem2[1]] = 'K'; rnk[rem2[2]] = 'R';
    return std::string(rnk, rnk + 8);
}

void Position::setChess960StartPos(int index) {
    index = std::clamp(index, 0, 959);
    const std::string back = chess960BackRank(index);
    std::string black = back;
    for (char& c : black) c = char(std::tolower(static_cast<unsigned char>(c)));
    setFen(black + "/pppppppp/8/8/8/8/PPPPPPPP/" + back + " w KQkq - 0 1");
    chess960 = true;
}

static void assignCastleRight(Position& pos, int color, int rookSq) {
    const int k = pos.kingSq[color];
    if (k < 0 || rookSq < 0) return;
    const int rank = (color == WHITE) ? 0 : 7;
    if (rankOf(rookSq) != rank) return;
    if (typeOf(pos.board[rookSq]) != ROOK || colorOf(pos.board[rookSq]) != color) return;
    if (fileOf(rookSq) > fileOf(k)) { pos.castling |= (color==WHITE)?CR_WK:CR_BK; pos.castleRook[color][1]=int8_t(rookSq); }
    else if (fileOf(rookSq) < fileOf(k)) { pos.castling |= (color==WHITE)?CR_WQ:CR_BQ; pos.castleRook[color][0]=int8_t(rookSq); }
}


std::string Position::uciMove(Move m) const {
    if (chess960 && m.isCastle()) {
        const int us = board[m.from()] ? colorOf(board[m.from()]) : stm;
        const int sideIdx = (fileOf(m.to()) == 6) ? 1 : 0;
        const int rFrom = castleRook[us][sideIdx];
        if (rFrom >= 0) {
            std::string s = squareName(m.from()) + squareName(rFrom);
            if (m.isPromo()) s += " nbrq"[m.promo()];
            return s;
        }
    }
    return m.uci();
}

bool Position::setFen(const std::string& fen) {
    clear();
    std::istringstream ss(fen);
    std::string boardPart, sidePart, castlePart, epPart;
    int half = 0, full = 1;
    if (!(ss >> boardPart)) return false;
    ss >> sidePart;
    if (!(ss >> castlePart)) castlePart = "-";
    if (!(ss >> epPart)) epPart = "-";
    if (!(ss >> half)) half = 0;
    if (!(ss >> full)) full = 1;

    int r = 7, f = 0;
    for (char ch : boardPart) {
        if (ch == '/') { --r; f = 0; continue; }
        if (std::isdigit(static_cast<unsigned char>(ch))) { f += ch - '0'; continue; }
        if (r < 0 || f > 7) return false;
        int color = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
        int type = NO_TYPE;
        switch (std::tolower(static_cast<unsigned char>(ch))) {
        case 'p': type = PAWN; break; case 'n': type = KNIGHT; break; case 'b': type = BISHOP; break;
        case 'r': type = ROOK; break; case 'q': type = QUEEN; break; case 'k': type = KING; break;
        default: return false;
        }
        int sq = makeSquare(f, r);
        addPiece(sq, makePiece(color, type));
        if (type == KING) kingSq[color] = int8_t(sq);
        ++f;
    }
    if (kingSq[WHITE] < 0 || kingSq[BLACK] < 0) return false;

    stm = (!sidePart.empty() && sidePart[0] == 'b') ? BLACK : WHITE;
    if (stm == BLACK) hash ^= zob::side;

    auto findOuterRook = [&](int color, bool kingSide) -> int {
        const int rank = (color == WHITE) ? 0 : 7;
        const int kFile = fileOf(kingSq[color]);
        if (kingSide) {
            for (int fi = 7; fi > kFile; --fi) { int sq = makeSquare(fi, rank); if (typeOf(board[sq]) == ROOK && colorOf(board[sq]) == color) return sq; }
        } else {
            for (int fi = 0; fi < kFile; ++fi) { int sq = makeSquare(fi, rank); if (typeOf(board[sq]) == ROOK && colorOf(board[sq]) == color) return sq; }
        }
        return -1;
    };
    if (castlePart != "-") {
        for (char ch : castlePart) {
            if (ch == 'K') assignCastleRight(*this, WHITE, findOuterRook(WHITE, true));
            else if (ch == 'Q') assignCastleRight(*this, WHITE, findOuterRook(WHITE, false));
            else if (ch == 'k') assignCastleRight(*this, BLACK, findOuterRook(BLACK, true));
            else if (ch == 'q') assignCastleRight(*this, BLACK, findOuterRook(BLACK, false));
            else if (ch >= 'A' && ch <= 'H') { chess960 = true; assignCastleRight(*this, WHITE, makeSquare(ch - 'A', 0)); }
            else if (ch >= 'a' && ch <= 'h') { chess960 = true; assignCastleRight(*this, BLACK, makeSquare(ch - 'a', 7)); }
        }
    }
    if ((castling & (CR_WK|CR_WQ)) && (kingSq[WHITE] != makeSquare(4,0) ||
            (castling & CR_WK && castleRook[WHITE][1] != makeSquare(7,0)) ||
            (castling & CR_WQ && castleRook[WHITE][0] != makeSquare(0,0)))) chess960 = true;
    if ((castling & (CR_BK|CR_BQ)) && (kingSq[BLACK] != makeSquare(4,7) ||
            (castling & CR_BK && castleRook[BLACK][1] != makeSquare(7,7)) ||
            (castling & CR_BQ && castleRook[BLACK][0] != makeSquare(0,7)))) chess960 = true;

    hash ^= zob::castling[castling];
    if (epPart.size() >= 2 && epPart[0] != '-') {
        int epsq = parseSquare(epPart);
        if (epsq >= 0) { ep = int8_t(epsq); hash ^= zob::epFile[fileOf(ep)]; }
    }
    halfmove = std::max(0, half);
    fullmove = std::max(1, full);
    return true;
}

std::string Position::fen() const {
    std::string out;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            int p = board[makeSquare(f, r)];
            if (!p) { ++empty; continue; }
            if (empty) { out += char('0' + empty); empty = 0; }
            char ch = '?';
            switch (typeOf(p)) {
            case PAWN: ch = 'p'; break; case KNIGHT: ch = 'n'; break; case BISHOP: ch = 'b'; break;
            case ROOK: ch = 'r'; break; case QUEEN: ch = 'q'; break; case KING: ch = 'k'; break;
            default: break;
            }
            if (colorOf(p) == WHITE) ch = char(std::toupper(ch));
            out += ch;
        }
        if (empty) out += char('0' + empty);
        if (r) out += '/';
    }
    out += ' ';
    out += (stm == WHITE ? 'w' : 'b');
    out += ' ';
    if (castling) {
        if (chess960) {
            if ((castling & CR_WK) && castleRook[WHITE][1] >= 0) out += char('A' + fileOf(castleRook[WHITE][1]));
            if ((castling & CR_WQ) && castleRook[WHITE][0] >= 0) out += char('A' + fileOf(castleRook[WHITE][0]));
            if ((castling & CR_BK) && castleRook[BLACK][1] >= 0) out += char('a' + fileOf(castleRook[BLACK][1]));
            if ((castling & CR_BQ) && castleRook[BLACK][0] >= 0) out += char('a' + fileOf(castleRook[BLACK][0]));
        } else {
            if (castling & CR_WK) out += 'K';
            if (castling & CR_WQ) out += 'Q';
            if (castling & CR_BK) out += 'k';
            if (castling & CR_BQ) out += 'q';
        }
    } else out += '-';
    out += ' ';
    out += ep >= 0 ? squareName(ep) : "-";
    out += ' ' + std::to_string(halfmove) + ' ' + std::to_string(fullmove);
    return out;
}

std::string Position::toAscii() const {
    std::string out;
    static const char* letters = ".PNBRQKpnbrqk";
    for (int r = 7; r >= 0; --r) {
        out += std::to_string(r + 1) + " ";
        for (int f = 0; f < 8; ++f) {
            int p = board[makeSquare(f, r)];
            out += letters[p];
            out += ' ';
        }
        out += '\n';
    }
    out += "  a b c d e f g h\n";
    return out;
}

void Position::regenKings() {
    kingSq[0] = kingSq[1] = -1;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (typeOf(p) == KING) kingSq[colorOf(p)] = int8_t(sq);
    }
}

bool Position::attacked(int sq, int by) const {
    // Pawns
    if (by == WHITE) {
        int s = sq - 17;
        if (onBoard(s) && board[s] == makePiece(WHITE, PAWN)) return true;
        s = sq - 15;
        if (onBoard(s) && board[s] == makePiece(WHITE, PAWN)) return true;
    } else {
        int s = sq + 17;
        if (onBoard(s) && board[s] == makePiece(BLACK, PAWN)) return true;
        s = sq + 15;
        if (onBoard(s) && board[s] == makePiece(BLACK, PAWN)) return true;
    }
    // Knights
    for (int d : tbl.knightOffs) {
        int s = sq + d;
        if (onBoard(s) && board[s] == makePiece(by, KNIGHT)) return true;
    }
    // King
    for (int d : tbl.kingOffs) {
        int s = sq + d;
        if (onBoard(s) && board[s] == makePiece(by, KING)) return true;
    }
    // Bishops / queens
    static const int diag[4] = {15, 17, -15, -17};
    for (int d : diag) {
        for (int s = sq + d; onBoard(s); s += d) {
            int p = board[s];
            if (!p) continue;
            if (colorOf(p) == by && (typeOf(p) == BISHOP || typeOf(p) == QUEEN)) return true;
            break;
        }
    }
    // Rooks / queens
    static const int orth[4] = {1, -1, 16, -16};
    for (int d : orth) {
        for (int s = sq + d; onBoard(s); s += d) {
            int p = board[s];
            if (!p) continue;
            if (colorOf(p) == by && (typeOf(p) == ROOK || typeOf(p) == QUEEN)) return true;
            break;
        }
    }
    return false;
}

void Position::genMoves(MoveList& out) const {
    const int us = stm;
    const int them = us ^ 1;
    const int up = us == WHITE ? 16 : -16;
    const int startRank = us == WHITE ? 1 : 6;
    const int promoRank = us == WHITE ? 6 : 1;

    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (!p || colorOf(p) != us) continue;
        switch (typeOf(p)) {
        case PAWN: {
            int one = sq + up;
            if (onBoard(one) && !board[one]) {
                if (rankOf(sq) == promoRank) {
                    for (int pr = KNIGHT; pr <= QUEEN; ++pr) out.push_back(Move::make(sq, one, pr, MF_PROMO));
                } else {
                    out.push_back(Move::make(sq, one));
                    int two = sq + 2 * up;
                    if (rankOf(sq) == startRank && !board[two]) out.push_back(Move::make(sq, two, 0, MF_DOUBLE));
                }
            }
            for (int d : {up - 1, up + 1}) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (target && colorOf(target) == them) {
                    if (rankOf(sq) == promoRank) {
                        for (int pr = KNIGHT; pr <= QUEEN; ++pr) out.push_back(Move::make(sq, to, pr, MF_PROMO_CAPTURE));
                    } else out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                } else if (to == ep && !target) {
                    out.push_back(Move::make(sq, to, 0, MF_EP));
                }
            }
            break;
        }
        case KNIGHT: {
            for (int d : tbl.knightOffs) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (!target) out.push_back(Move::make(sq, to));
                else if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
            }
            break;
        }
        case BISHOP:
        case ROOK:
        case QUEEN: {
            static const int diag[4] = {15, 17, -15, -17};
            static const int orth[4] = {1, -1, 16, -16};
            int t = typeOf(p);
            for (int i = 0; i < (t == BISHOP ? 4 : 4); ++i) {
                if (t != ROOK) {
                    for (int to = sq + diag[i]; onBoard(to); to += diag[i]) {
                        int target = board[to];
                        if (!target) { out.push_back(Move::make(sq, to)); continue; }
                        if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                        break;
                    }
                }
                if (t != BISHOP) {
                    for (int to = sq + orth[i]; onBoard(to); to += orth[i]) {
                        int target = board[to];
                        if (!target) { out.push_back(Move::make(sq, to)); continue; }
                        if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                        break;
                    }
                }
            }
            break;
        }
        case KING: {
            for (int d : tbl.kingOffs) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (!target) out.push_back(Move::make(sq, to));
                else if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
            }
            if (sq == kingSq[us]) {
                const int rank = (us == WHITE) ? 0 : 7;
                auto tryCastle = [&](bool kingSide, uint8_t right, int sideIdx) {
                    if (!(castling & right)) return;
                    const int rSq = castleRook[us][sideIdx];
                    if (rSq < 0 || board[rSq] != makePiece(us, ROOK)) return;
                    const int kFrom = sq;
                    const int kTo = makeSquare(kingSide ? 6 : 2, rank);
                    const int rTo = makeSquare(kingSide ? 5 : 3, rank);
                    // Squares between king and rook (exclusive) must be empty.
                    const int kf = fileOf(kFrom), rf = fileOf(rSq);
                    for (int f = std::min(kf, rf) + 1; f < std::max(kf, rf); ++f) {
                        const int s = makeSquare(f, rank);
                        if (s == kFrom || s == rSq) continue;
                        if (board[s]) return;
                    }
                    // King/rook destination squares must be empty or occupied by the other piece.
                    if (board[kTo] && kTo != kFrom && kTo != rSq) return;
                    if (board[rTo] && rTo != kFrom && rTo != rSq) return;
                    // King must not pass through or end on an attacked square.
                    const int step = (kTo > kFrom) ? 1 : (kTo < kFrom ? -1 : 0);
                    for (int f = kf; ; f += step) {
                        if (attacked(makeSquare(f, rank), them)) return;
                        if (f == fileOf(kTo)) break;
                    }
                    out.push_back(Move::make(kFrom, kTo, 0, MF_CASTLE));
                };
                tryCastle(true, (us == WHITE) ? CR_WK : CR_BK, 1);
                tryCastle(false, (us == WHITE) ? CR_WQ : CR_BQ, 0);
            }
            break;
        }
        default: break;
        }
    }
}

void Position::genCaptures(MoveList& out) const {
    MoveList all;
    all.reserve(MAX_MOVES);
    genMoves(all);
    for (Move m : all) {
        if (m.isCapture() || m.isPromo()) out.push_back(m);
    }
}

void Position::genQuiet(MoveList& out) const {
    MoveList all;
    all.reserve(MAX_MOVES);
    genMoves(all);
    for (Move m : all) {
        if (!m.isCapture() && !m.isPromo()) out.push_back(m);
    }
}

void Position::pushUndo(int8_t captured) {
    UndoInfo u;
    u.captured = captured;
    u.castling = castling;
    u.ep = ep;
    u.halfmove = halfmove;
    u.hash = hash;
    undo.push_back(u);
}

void Position::popUndo() {
    const UndoInfo& u = undo.back();
    castling = u.castling;
    ep = u.ep;
    halfmove = u.halfmove;
    hash = u.hash;
    undo.pop_back();
}

void Position::updateCastleHash(uint8_t before) {
    if (before != castling) hash ^= zob::castling[before] ^ zob::castling[castling];
}

void Position::makeMove(Move m) {
    const int from = m.from(), to = m.to();
    const int p = board[from];
    const int us = colorOf(p);
    const int them = us ^ 1;
    const int captured = board[to];

    pushUndo(int8_t(captured));
    history.push_back(hash);

    if (ep >= 0) hash ^= zob::epFile[fileOf(ep)];
    const uint8_t oldCastling = castling;

    if (m.flags() == MF_EP) {
        int capSq = to + (us == WHITE ? -16 : 16);
        removePiece(capSq);
    } else if (captured && !m.isCastle()) {
        hash ^= zob::pieces[colorOf(captured)][typeOf(captured)][to];
        board[to] = 0;
    }

    if (m.isCastle()) {
        const int rank = (us == WHITE) ? 0 : 7;
        const bool kingSide = (fileOf(to) == 6);
        const int sideIdx = kingSide ? 1 : 0;
        const int rFrom = castleRook[us][sideIdx];
        const int rTo = makeSquare(kingSide ? 5 : 3, rank);
        // Remove king and rook from original squares (handles 960 overlaps).
        hash ^= zob::pieces[us][KING][from];
        board[from] = 0;
        if (rFrom >= 0) { hash ^= zob::pieces[us][ROOK][rFrom]; board[rFrom] = 0; }
        // Place king and rook on destination squares.
        hash ^= zob::pieces[us][KING][to];
        board[to] = int8_t(makePiece(us, KING));
        if (rFrom >= 0) { hash ^= zob::pieces[us][ROOK][rTo]; board[rTo] = int8_t(makePiece(us, ROOK)); }
        kingSq[us] = int8_t(to);
        castling &= us == WHITE ? uint8_t(~(CR_WK | CR_WQ)) : uint8_t(~(CR_BK | CR_BQ));
    } else {
        movePiece(from, to);
        if (m.isPromo()) {
            int promo = m.promo();
            hash ^= zob::pieces[us][PAWN][to];
            board[to] = int8_t(makePiece(us, promo));
            hash ^= zob::pieces[us][promo][to];
        }
        if (typeOf(p) == KING) {
            kingSq[us] = int8_t(to);
            castling &= us == WHITE ? uint8_t(~(CR_WK | CR_WQ)) : uint8_t(~(CR_BK | CR_BQ));
        }
    }

    // Clear castling rights if a rook leaves/captured on its original castling square.
    auto clearRookSquare = [&](int sq) {
        for (int c = 0; c < 2; ++c) for (int s = 0; s < 2; ++s) {
            if (castleRook[c][s] == sq) castling &= uint8_t(~((c==WHITE ? (s?CR_WK:CR_WQ) : (s?CR_BK:CR_BQ))));
        }
    };
    clearRookSquare(from);
    clearRookSquare(to);
    updateCastleHash(oldCastling);

    halfmove = (typeOf(p) == PAWN || captured) ? 0 : halfmove + 1;
    ep = -1;
    if (typeOf(p) == PAWN && m.flags() == MF_DOUBLE) {
        int candidate = from + (us == WHITE ? 16 : -16);
        bool capturable = false;
        for (int d : {-17, -15, 17, 15}) {
            int s = candidate + d;
            if (onBoard(s) && board[s] == makePiece(them, PAWN)) { capturable = true; break; }
        }
        if (capturable) { ep = int8_t(candidate); hash ^= zob::epFile[fileOf(ep)]; }
    }
    if (us == BLACK) ++fullmove;
    stm = them;
    hash ^= zob::side;
}

void Position::unmakeMove(Move m) {
    const int from = m.from(), to = m.to();
    stm ^= 1;
    const int us = stm;
    const int them = us ^ 1;
    if (us == BLACK) --fullmove;

    if (m.isCastle()) {
        const int rank = (us == WHITE) ? 0 : 7;
        const bool kingSide = (fileOf(to) == 6);
        const int sideIdx = kingSide ? 1 : 0;
        const int rFrom = castleRook[us][sideIdx];
        const int rTo = makeSquare(kingSide ? 5 : 3, rank);
        // Clear current king/rook squares (960 overlaps).
        hash ^= zob::pieces[us][KING][to];
        board[to] = 0;
        if (rTo >= 0) { hash ^= zob::pieces[us][ROOK][rTo]; board[rTo] = 0; }
        // Restore.
        hash ^= zob::pieces[us][KING][from];
        board[from] = int8_t(makePiece(us, KING));
        if (rFrom >= 0) { hash ^= zob::pieces[us][ROOK][rFrom]; board[rFrom] = int8_t(makePiece(us, ROOK)); }
        kingSq[us] = int8_t(from);
    } else {
        if (typeOf(board[to]) == KING) kingSq[us] = int8_t(from);
        if (m.isPromo()) {
            hash ^= zob::pieces[us][m.promo()][to];
            board[to] = int8_t(makePiece(us, PAWN));
            hash ^= zob::pieces[us][PAWN][to];
        }
        movePiece(to, from);
        const int8_t captured = undo.back().captured;
        if (m.flags() == MF_EP) {
            int capSq = to + (us == WHITE ? -16 : 16);
            addPiece(capSq, makePiece(them, PAWN));
        } else if (captured) {
            addPiece(to, captured);
        }
        popUndo();
        if (!history.empty()) history.pop_back();
        return;
    }

    // Castle: no captured piece to restore (undo.captured is 0).
    popUndo();
    if (!history.empty()) history.pop_back();
}

void Position::makeNull() {
    pushUndo(0);
    history.push_back(hash);
    if (ep >= 0) hash ^= zob::epFile[fileOf(ep)];
    ep = -1;
    halfmove = 0;
    stm ^= 1;
    hash ^= zob::side;
}

void Position::unmakeNull() {
    stm ^= 1;
    popUndo();
    if (!history.empty()) history.pop_back();
}

bool Position::isLegal(Move m) const {
    Position& self = const_cast<Position&>(*this);
    const int us = stm;
    self.makeMove(m);
    bool ok = !attacked(kingSq[us], us ^ 1);
    self.unmakeMove(m);
    return ok;
}

bool Position::anyLegalMove() const {
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    for (Move m : moves) if (isLegal(m)) return true;
    return false;
}

int Position::countLegalMoves() {
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    int n = 0;
    for (Move m : moves) if (isLegal(m)) ++n;
    return n;
}

bool Position::isRepetition(int count) const {
    int seen = 0;
    const size_t n = history.size();
    for (size_t i = n; i-- > 0;) {
        if (history[i] == hash) {
            ++seen;
            if (seen >= count) return true;
            if (n - i > 100) break;
        }
    }
    return false;
}

bool Position::isInsufficientMaterial() const {
    int knights[2] = {0, 0}, bishops[2] = {0, 0};
    int bishopsLight = 0, bishopsDark = 0;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        switch (typeOf(p)) {
        case PAWN: case ROOK: case QUEEN: return false;
        case KNIGHT: ++knights[colorOf(p)]; break;
        case BISHOP:
            ++bishops[colorOf(p)];
            if ((fileOf(sq) + rankOf(sq)) & 1) ++bishopsLight; else ++bishopsDark;
            break;
        default: break;
        }
    }
    if (knights[0] + knights[1] == 0) {
        if (bishops[0] + bishops[1] == 0) return true;
        if (bishops[0] + bishops[1] == 1) return true;
        if (bishopsLight == 0 || bishopsDark == 0) return true;
    }
    if (bishops[0] + bishops[1] == 0 && knights[0] + knights[1] == 1) return true;
    return false;
}

bool Position::isDraw() const {
    if (halfmove >= 100) return true;
    if (isInsufficientMaterial()) return true;
    if (isRepetition(2)) return true;
    return false;
}

uint64_t Position::computeHash() const {
    uint64_t h = 0;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (p) h ^= zob::pieces[colorOf(p)][typeOf(p)][sq];
    }
    h ^= zob::castling[castling];
    if (ep >= 0) h ^= zob::epFile[fileOf(ep)];
    if (stm == BLACK) h ^= zob::side;
    return h;
}

std::string Position::toSan(Move m) const {
    if (m.isCastle()) return fileOf(m.to()) == 6 ? "O-O" : "O-O-O";
    const int p = board[m.from()];
    const int t = typeOf(p);
    std::string san;

    if (t != PAWN) {
        san += " PNBRQK"[t];
        // disambiguation
        MoveList all;
        all.reserve(MAX_MOVES);
        genMoves(all);
        std::vector<Move> sameFile, sameRank, ambiguous;
        for (Move other : all) {
            if (other.from() == m.from() || other.to() != m.to()) continue;
            if (typeOf(board[other.from()]) != t) continue;
            if (!isLegal(other)) continue;
            ambiguous.push_back(other);
            if (fileOf(other.from()) == fileOf(m.from())) sameFile.push_back(other);
            if (rankOf(other.from()) == rankOf(m.from())) sameRank.push_back(other);
        }
        if (!ambiguous.empty()) {
            bool needFile = true, needRank = true;
            if (!sameFile.empty() && !sameRank.empty()) {
                bool fileUnique = true;
                for (Move other : sameFile) if (rankOf(other.from()) != rankOf(m.from())) fileUnique = false;
                if (fileUnique) needRank = false;
                else {
                    bool rankUnique = true;
                    for (Move other : sameRank) if (fileOf(other.from()) != fileOf(m.from())) rankUnique = false;
                    if (rankUnique) needFile = false;
                }
            } else if (!sameFile.empty()) needFile = false;
            else if (!sameRank.empty()) needRank = false;
            else { needFile = false; needRank = false; }
            if (needFile) san += char('a' + fileOf(m.from()));
            if (needRank) san += char('1' + rankOf(m.from()));
        }
    }

    if (m.isCapture()) {
        if (t == PAWN) san += char('a' + fileOf(m.from()));
        san += 'x';
    }
    san += squareName(m.to());
    if (m.isPromo()) { san += '='; san += " PNBRQK"[m.promo()]; }

    // check / mate suffix
    Position copy = *this;
    copy.makeMove(m);
    if (copy.inCheck()) {
        if (!copy.anyLegalMove()) san += '#';
        else san += '+';
    }
    return san;
}

Move Position::parseUci(const std::string& uci) const {
    if (uci.size() < 4) return Move();
    int from = parseSquare(uci.substr(0, 2));
    int to = parseSquare(uci.substr(2, 2));
    if (from < 0 || to < 0) return Move();
    int promo = 0;
    if (uci.size() > 4) {
        switch (std::tolower(static_cast<unsigned char>(uci[4]))) {
        case 'n': promo = KNIGHT; break;
        case 'b': promo = BISHOP; break;
        case 'r': promo = ROOK; break;
        case 'q': promo = QUEEN; break;
        default: break;
        }
    }
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    // Direct match.
    for (Move m : moves) {
        if (m.from() == from && m.to() == to && (promo == 0 || m.promo() == promo)) {
            if (promo == 0 && m.isPromo()) continue;
            return m;
        }
    }
    // Chess960 / XBoard-style castling: king moves onto its own rook square.
    if (typeOf(board[from]) == KING) {
        for (Move m : moves) {
            if (!m.isCastle() || m.from() != from) continue;
            const int us = colorOf(board[from]);
            const bool kingSide = (fileOf(m.to()) == 6);
            const int rFrom = castleRook[us][kingSide ? 1 : 0];
            if (to == rFrom) return m;
        }
    }
    return Move();
}

Move Position::resolveMove(Move m) const {
    if (m.isNull()) return Move();
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    const bool wantCastle = m.isCastle();
    for (Move cand : moves) {
        if (cand.from() != m.from() || cand.to() != m.to()) continue;
        if (cand.isCastle() != wantCastle) continue;
        if (m.promo() != 0 && cand.promo() != m.promo()) continue;
        if (m.promo() == 0 && cand.isPromo()) continue;
        if (!isLegal(cand)) continue;
        return cand;
    }
    return Move();
}

Move Position::parseSan(const std::string& input) const {
    std::string san;
    for (char ch : input) if (ch != '!' && ch != '?') san += ch;
    while (!san.empty() && (san.back() == '+' || san.back() == '#')) san.pop_back();
    if (san == "0-0" || san == "O-O" || san == "oo" || san == "0-0-0" || san == "O-O-O") {
        const bool kingSide = !(san == "0-0-0" || san == "O-O-O");
        MoveList moves;
        moves.reserve(MAX_MOVES);
        genMoves(moves);
        for (Move m : moves) {
            if (m.isCastle() && (kingSide == (fileOf(m.to()) == 6)) && isLegal(m)) return m;
        }
        return Move();
    }

    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    int promo = 0;
    size_t eq = san.find('=');
    if (eq != std::string::npos && eq + 1 < san.size()) {
        switch (std::tolower(static_cast<unsigned char>(san[eq + 1]))) {
        case 'n': promo = KNIGHT; break;
        case 'b': promo = BISHOP; break;
        case 'r': promo = ROOK; break;
        case 'q': promo = QUEEN; break;
        default: break;
        }
        san = san.substr(0, eq);
    }
    std::string target = san.size() >= 2 ? san.substr(san.size() - 2) : san;
    int to = parseSquare(target);
    if (to < 0) return Move();
    std::string prefix = san.substr(0, san.size() - 2);

    int pieceType = PAWN;
    if (!prefix.empty() && std::isupper(static_cast<unsigned char>(prefix[0]))) {
        char c = prefix[0];
        switch (c) {
        case 'N': pieceType = KNIGHT; prefix.erase(0, 1); break;
        case 'B': pieceType = BISHOP; prefix.erase(0, 1); break;
        case 'R': pieceType = ROOK; prefix.erase(0, 1); break;
        case 'Q': pieceType = QUEEN; prefix.erase(0, 1); break;
        case 'K': pieceType = KING; prefix.erase(0, 1); break;
        default: break;
        }
    }
    prefix.erase(std::remove(prefix.begin(), prefix.end(), 'x'), prefix.end());
    int fromFile = -1, fromRank = -1;
    for (char c : prefix) {
        if (c >= 'a' && c <= 'h') fromFile = c - 'a';
        else if (c >= '1' && c <= '8') fromRank = c - '1';
    }
    for (Move m : moves) {
        if (m.to() != to) continue;
        if (typeOf(board[m.from()]) != pieceType) continue;
        if (m.isPromo() && promo && m.promo() != promo) continue;
        if (fromFile >= 0 && fileOf(m.from()) != fromFile) continue;
        if (fromRank >= 0 && rankOf(m.from()) != fromRank) continue;
        if (!isLegal(m)) continue;
        return m;
    }
    return Move();
}

} // namespace arena
