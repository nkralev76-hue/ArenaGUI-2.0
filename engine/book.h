#pragma once
#include "../core/chess.h"
#include <random>

namespace arena {

// Tiny built-in opening book: only used to add variety, keyed by position hash.
class Book {
public:
    Book();
    Move probe(const Position& pos, std::mt19937& rng) const;
    size_t size() const { return entries_.size(); }

private:
    struct Entry { uint64_t hash; Move move; };
    std::vector<Entry> entries_;
    void addLine(const char* sanLine);
};

} // namespace arena
