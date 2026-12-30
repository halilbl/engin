#pragma once

#include "types.h"
#include "board.h"

#include <cstdint>

std::uint64_t perft(const Board& board, int depth);
