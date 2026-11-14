// Engine search: iterative deepening PVS with transposition table.
#pragma once

#include "../core/chess.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>

namespace arena {

struct SearchLimits {
    int depth = 0;
    int64_t movetime = 0;
    int64_t nodes = 0;
    int wtime = 0, btime = 0, winc = 0, binc = 0;
    int movestogo = 0;
    bool infinite = false;
    std::vector<Move> searchMoves;
};

struct SearchLine {
    int multipv = 1;
    int score = 0;
    bool mate = false;
    std::vector<Move> pv;
};

struct SearchInfo {
    int depth = 0;
    int seldepth = 0;
    uint64_t nodes = 0;
    int timeMs = 0;
    int hashfull = 0;
    std::vector<SearchLine> lines;
};

using InfoCallback = std::function<void(const SearchInfo&)>;

enum Bound : uint8_t { BOUND_NONE = 0, BOUND_EXACT = 1, BOUND_LOWER = 2, BOUND_UPPER = 3 };

struct TTEntry {
    uint32_t key = 0;
    Move move;
    int16_t score = 0;
    uint8_t depth = 0;
    uint8_t bound = BOUND_NONE;
    uint8_t age = 0;
};

class Search {
public:
    explicit Search(size_t hashMb = 64);
    ~Search();

    void setHash(size_t mb);
    void clear();
    void setMultipv(int n);
    int multipv() const { return multipv_; }
    void setSkill(int level);
    void setContempt(int cp) { contempt_ = cp; }

    Move search(Position& pos, const SearchLimits& limits, const InfoCallback& cb);
    void stop();
    bool stopped() const { return stop_.load(std::memory_order_relaxed); }
    uint64_t nodes() const { return nodes_; }
    static uint64_t perft(Position& pos, int depth);

private:
    int negamax(Position& pos, int depth, int alpha, int beta, int ply, bool isPv, bool allowNull);
    int quiescence(Position& pos, int alpha, int beta, int ply);
    void scoreMoves(Position& pos, MoveList& moves, Move ttMove, int ply);
    void updatePv(int ply, Move m);
    std::vector<Move> extractPv(Position pos, int maxLen);
    void checkTime();
    void report(int depth, int alpha, int beta, const std::vector<SearchLine>& lines, int elapsed);
    void storeTT(uint64_t hash, int depth, int score, Bound bound, Move m, int ply);
    int probeTT(uint64_t hash, int depth, int alpha, int beta, int ply, Move& ttMove);

    std::vector<TTEntry> tt_;
    size_t ttMask_ = 0;
    uint8_t age_ = 0;

    std::atomic<bool> stop_{false};
    uint64_t nodes_ = 0;
    int seldepth_ = 0;
    int multipv_ = 1;
    int contempt_ = 15;
    int skill_ = 20;

    int64_t softLimit_ = 0;
    int64_t hardLimit_ = 0;
    int64_t startTime_ = 0;
    bool useTime_ = false;
    uint64_t nodeLimit_ = 0;

    // PV table
    Move pvTable_[MAX_PLY][MAX_PLY];
    int pvLen_[MAX_PLY]{};

    Move killers_[MAX_PLY][2];
    int history_[2][128][128]{};
    uint64_t lastHash_ = 0;
};

} // namespace arena
