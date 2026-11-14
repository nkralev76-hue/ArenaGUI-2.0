#include "../core/chess.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

using namespace arena;

static uint64_t nodes = 0;

static void perft(Position& pos, int depth) {
    if (depth == 0) { ++nodes; return; }
    MoveList moves;
    moves.reserve(256);
    pos.genMoves(moves);
    for (Move m : moves) {
        if (!pos.isLegal(m)) continue;
        pos.makeMove(m);
        perft(pos, depth - 1);
        pos.unmakeMove(m);
    }
}

int main(int argc, char** argv) {
    zob::init();
    struct Case { const char* fen; int depth; uint64_t expect; };
    std::vector<Case> cases = {
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281},
        {"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862},
        {"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624},
        {"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333},
        {"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487},
        {"r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 4, 3894594},
    };
    int failures = 0;
    for (auto& c : cases) {
        Position pos;
        if (!pos.setFen(c.fen)) { printf("FEN parse failed: %s\n", c.fen); ++failures; continue; }
        nodes = 0;
        auto t0 = std::chrono::steady_clock::now();
        perft(pos, c.depth);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        bool ok = nodes == c.expect;
        printf("%s depth %d nodes %llu expect %llu  (%.1f knps)\n", ok ? "PASS" : "FAIL", c.depth,
               (unsigned long long)nodes, (unsigned long long)c.expect,
               ms > 0 ? nodes / ms : 0.0);
        if (!ok) ++failures;
    }
    printf(failures ? "PERFT FAILURES: %d\n" : "ALL PERFT PASSED\n", failures);
    return failures ? 1 : 0;
}
