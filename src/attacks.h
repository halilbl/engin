#pragma once

#include "types.h"
#include "board.h"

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

	// Pawn steps, NO_SQUARE if off the board. Right = towards the h-file, left = towards the a-file for both colors.
	constexpr int whitePawnForward(int sq) { return (sq < 56) ? sq + 8 : NO_SQUARE; }
	constexpr int whitePawnRightDiagonal(int sq) { return (sq < 56 && sq % 8 != 7) ? sq + 9 : NO_SQUARE; }
	constexpr int whitePawnLeftDiagonal(int sq) { return (sq < 56 && sq % 8 != 0) ? sq + 7 : NO_SQUARE; }

	constexpr int blackPawnForward(int sq) { return (sq >= 8) ? sq - 8 : NO_SQUARE; }
	constexpr int blackPawnRightDiagonal(int sq) { return (sq >= 8 && sq % 8 != 7) ? sq - 7 : NO_SQUARE; }
	constexpr int blackPawnLeftDiagonal(int sq) { return (sq >= 8 && sq % 8 != 0) ? sq - 9 : NO_SQUARE; }

	// All functions: squares a piece of color c on sq (0-63) can reach.
	// Enemy pieces are included (captures), c's own pieces are not. What stands on sq is not checked.

	// deltas: KNIGHT_DELTAS or KING_DELTAS
	bitboard getLeaperAttack(const Board& board, int sq, const std::array<std::array<int, 2>, 8>& deltas, COLOR c);

	// deltas: ROOK_DELTAS or BISHOP_DELTAS. Each ray stops at the first piece it meets.
	bitboard getSlidingAttack(const Board& board, int sq, const std::array<std::array<int, 2>, 4>& deltas, COLOR c);

	// Pushes to empty squares, captures and en passant. Diagonals without anything to capture are not included.
	bitboard getPawnAttack(const Board& board, int sq, COLOR c);
}
