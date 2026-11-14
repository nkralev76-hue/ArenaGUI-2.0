// Engine evaluation: tapered material + piece-square tables + positional terms.
#pragma once
#include "../core/chess.h"

namespace arena {
namespace eval {

void init();
int evaluate(const Position& pos);

constexpr int MATE = 32000;
constexpr int MATE_IN_MAX = MATE - 2 * MAX_PLY;
constexpr int INF = 32500;
constexpr int DRAW = 0;

} // namespace eval
} // namespace arena
