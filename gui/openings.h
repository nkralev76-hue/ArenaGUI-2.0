// Opening names (ECO) recognised from the position.
#pragma once

#include "../core/chess.h"

#include <QString>

namespace arena {
namespace openings {

// e.g. "C50 Italian Game: Giuoco Piano"; empty when the position is not in the table.
QString nameFor(const Position& pos);

} // namespace openings
} // namespace arena
