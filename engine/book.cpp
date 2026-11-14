#include "book.h"

#include <algorithm>
#include <sstream>

namespace arena {

Book::Book() {
    const char* lines[] = {
        // 1.e4 group
        "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6 O-O Be7 Re1 b5 Bb3 d6 c3 O-O",
        "e4 e5 Nf3 Nc6 Bc4 Bc5 c3 Nf6 d3 d6 O-O O-O",
        "e4 e5 Nf3 Nc6 d4 exd4 Nxd4 Nf6 Nc3 Bb4",
        "e4 e5 Nf3 Nf6 Nxe5 d6 Nf3 Nxe4 d4 d5 Bd3 Nc6",
        "e4 e5 Nc3 Nf6 f4 d5 fxe5 Nxe4",
        "e4 e5 f4 exf4 Nf3 g5 h4 g4 Ne5",
        "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 a6 Be3 e6 f3 b5",
        "e4 c5 Nf3 Nc6 d4 cxd4 Nxd4 g6 Nc3 Bg7 Be3 Nf6 Bc4 O-O",
        "e4 c5 Nc3 Nc6 g3 g6 Bg2 Bg7 d3 d6 Be3 e5",
        "e4 c5 c3 d5 exd5 Qxd5 d4 Nf6 Nf3 e6",
        "e4 e6 d4 d5 Nc3 Nf6 e5 Nfd7 f4 c5 Nf3 Nc6",
        "e4 e6 d4 d5 Nd2 Nf6 e5 Nfd7 Bd3 c5 c3 Nc6",
        "e4 c6 d4 d5 e5 Bf5 Nf3 e6 Be2 c5 O-O Nd7",
        "e4 c6 d4 d5 Nc3 dxe4 Nxe4 Bf5 Ng3 Bg6 h4 h6",
        "e4 d5 exd5 Qxd5 Nc3 Qa5 d4 Nf6 Nf3 c6 Bc4 Bf5",
        "e4 Nf6 e5 Nd5 d4 d6 Nf3 dxe5 Nxe5 c6 Be2 Bf5",
        "e4 g6 d4 Bg7 Nc3 d6 f4 Nf6 Nf3 O-O Bd3 Na6",
        "e4 d6 d4 Nf6 Nc3 g6 f4 Bg7 Nf3 O-O Bd3 Na6",
        // 1.d4 group
        "d4 d5 c4 e6 Nc3 Nf6 Bg5 Be7 e3 O-O Nf3 h6 Bh4 b6",
        "d4 d5 c4 c6 Nf3 Nf6 Nc3 e6 Bg5 h6 Bh4 dxc4 e4 g5",
        "d4 d5 c4 dxc4 Nf3 Nf6 e3 e6 Bxc4 c5 O-O a6",
        "d4 d5 c4 e6 Nc3 c6 Nf3 Nf6 e3 Nbd7 Bd3 dxc4 Bxc4 b5",
        "d4 Nf6 c4 g6 Nc3 Bg7 e4 d6 Nf3 O-O Be2 e5 O-O Nc6 d5 Ne7",
        "d4 Nf6 c4 e6 Nc3 Bb4 e3 O-O Bd3 d5 Nf3 c5",
        "d4 Nf6 c4 e6 Nf3 b6 g3 Bb7 Bg2 Be7 O-O O-O",
        "d4 d5 Nf3 Nf6 c4 e6 Nc3 Be7 Bg5 O-O e3 h6",
        "d4 f5 g3 Nf6 Bg2 e6 Nf3 Be7 O-O O-O c4 d6",
        "d4 d5 Bf4 Nf6 e3 e6 Nf3 c5 c3 Nc6 Nbd2 Bd6",
        "d4 e6 c4 f5 g3 Nf6 Bg2 Be7 Nf3 O-O O-O d6",
        // 1.c4 / 1.Nf3
        "c4 e5 Nc3 Nf6 Nf3 Nc6 g3 d5 cxd5 Nxd5 Bg2 Nb6 O-O Be7",
        "c4 c5 Nf3 Nf6 Nc3 Nc6 g3 d5 cxd5 Nxd5 Bg2 Nc7 O-O e5",
        "c4 e6 Nc3 d5 d4 Nf6 Nf3 Be7 Bg5 O-O e3 h6",
        "Nf3 d5 g3 Nf6 Bg2 e6 O-O Be7 d4 O-O c4 dxc4",
        "Nf3 Nf6 c4 e6 Nc3 d5 d4 Be7 Bg5 O-O e3 h6",
        // 1.b3 / 1.f4 / 1.g3
        "b3 e5 Bb2 Nc6 e3 Nf6 Bb5 Bd6 Na3 O-O Nf3 Re8",
        "f4 d5 Nf3 g6 e3 Bg7 Be2 Nf6 O-O O-O d3 c5",
        "g3 d5 Bg2 e5 d3 Nf6 Nf3 Nc6 O-O Be7",
    };
    for (const char* line : lines) addLine(line);
    std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) { return a.hash < b.hash; });
}

void Book::addLine(const char* sanLine) {
    Position pos;
    pos.setStartPos();
    std::istringstream ss(sanLine);
    std::string san;
    while (ss >> san) {
        Move m = pos.parseSan(san);
        if (m.isNull()) break;
        entries_.push_back({pos.hash, m});
        pos.makeMove(m);
    }
}

Move Book::probe(const Position& pos, std::mt19937& rng) const {
    auto range = std::equal_range(entries_.begin(), entries_.end(), Entry{pos.hash, Move()},
                                  [](const Entry& a, const Entry& b) { return a.hash < b.hash; });
    if (range.first == range.second) return Move();
    const size_t n = size_t(range.second - range.first);
    const Entry& e = range.first[size_t(rng() % n)];
    return e.move;
}

} // namespace arena
