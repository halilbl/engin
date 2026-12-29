#pragma once

#include "types.h"

#include <array>

namespace attacks {
	// Piece moves as {rank, file} steps
	constexpr std::array<std::array<int, 2>, 8> KNIGHT_DELTAS{ {
		{2, -1}, {2, 1}, {1, -2}, {1, 2}, {-1, -2}, {-1, 2}, {-2, -1}, {-2, 1}
	} };

	constexpr std::array<std::array<int, 2>, 8> KING_DELTAS{ {
		{1, -1}, {1, 0}, {1, 1}, {0, -1}, {0, 1}, {-1, -1}, {-1, 0}, {-1, 1}
	} };

	constexpr std::array<std::array<int, 2>, 4> ROOK_DELTAS{ {
		{1, 0}, {-1, 0}, {0, 1}, {0, -1}
	} };

	constexpr std::array<std::array<int, 2>, 4> BISHOP_DELTAS{ {
		{1, 1}, {1, -1}, {-1, 1}, {-1, -1}
	} };

	// No function here knows the board or a color: the caller removes its own pieces from the result.

	// Squares a leaper on sq (0-63) attacks. deltas: KNIGHT_DELTAS or KING_DELTAS
	bitboard getLeaperAttack(int sq, const std::array<std::array<int, 2>, 8>& deltas);

	// Sliders. deltas: ROOK_DELTAS or BISHOP_DELTAS

	// Squares where a blocker changes the attack of a slider on sq (0-63).
	// The last square of each ray is left out: a piece there has nothing behind it to block.
	bitboard getSlidingMask(int sq, const std::array<std::array<int, 2>, 4>& deltas);

	// Squares a slider on sq (0-63) attacks. Each ray stops at the first blocker, whose square is included.
	bitboard getSlidingAttack(bitboard blocker, int sq, const std::array<std::array<int, 2>, 4>& deltas);
}
