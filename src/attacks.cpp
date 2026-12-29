#include "attacks.h"

bitboard attacks::getLeaperAttack(const Board& board, int sq, const std::array<std::array<int, 2>, 8>& deltas, COLOR c) {
	const int rank = sq / 8;
	const int file = sq % 8;

	bitboard attack_bitboard = 0ULL;
	for (const auto& d : deltas) {
		const int new_rank = rank + d[0];
		const int new_file = file + d[1];

		if (new_rank > 7 || new_rank < 0 || new_file > 7 || new_file < 0) {
			continue;
		}

		attack_bitboard |= 1ULL << (new_rank * 8 + new_file);
	}

	return attack_bitboard & ~board[c];
}

bitboard attacks::getSlidingAttack(const Board& board, int sq, const std::array<std::array<int, 2>, 4>& deltas, COLOR c) {
	const bitboard occupied = board.occupied();

	const int rank = sq / 8;
	const int file = sq % 8;

	bitboard attack_bitboard = 0ULL;
	for (const auto& d : deltas) {
		int next_rank = rank + d[0];
		int next_file = file + d[1];

		// The ray ends off the board or on the first piece, both the edge and the blocker square are included
		while (next_rank <= 7 && next_rank >= 0 && next_file <= 7 && next_file >= 0) {
			const bitboard next_sq = 1ULL << (next_rank * 8 + next_file);
			attack_bitboard |= next_sq;
			if (occupied & next_sq) break;

			next_rank += d[0];
			next_file += d[1];
		}
	}

	return attack_bitboard & ~board[c];
}

bitboard attacks::getPawnAttack(const Board& board, int sq, COLOR c) {
	const bool is_white = c == COLOR::WHITE;
	const int forward = is_white ? whitePawnForward(sq) : blackPawnForward(sq);
	const int left = is_white ? whitePawnLeftDiagonal(sq) : blackPawnLeftDiagonal(sq);
	const int right = is_white ? whitePawnRightDiagonal(sq) : blackPawnRightDiagonal(sq);
	const int start_rank = is_white ? 1 : 6;

	// The en passant square belongs to the side to move only
	const bool has_en_passant = c == board.getTurn() && board.getEnPassantSquare() != NO_SQUARE;
	const bitboard en_passant = has_en_passant ? 1ULL << board.getEnPassantSquare() : 0ULL;
	const bitboard targets = board[is_white ? COLOR::BLACK : COLOR::WHITE] | en_passant;
	const bitboard empty = ~board.occupied();

	bitboard pawnBB = 0ULL;
	if (left != NO_SQUARE) pawnBB |= targets & (1ULL << left);
	if (right != NO_SQUARE) pawnBB |= targets & (1ULL << right);

	if (forward != NO_SQUARE && (empty & (1ULL << forward))) {
		pawnBB |= 1ULL << forward;

		if (sq / 8 == start_rank) {
			const int double_forward = is_white ? whitePawnForward(forward) : blackPawnForward(forward);
			pawnBB |= empty & (1ULL << double_forward);
		}
	}

	return pawnBB;
}