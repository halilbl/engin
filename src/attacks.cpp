#include "attacks.h"

bitboard attacks::getLeaperAttack(int sq, const std::array<std::array<int, 2>, 8>& deltas) {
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

	return attack_bitboard;
}

bitboard attacks::getSlidingMask(int sq, const std::array<std::array<int, 2>, 4>& deltas) {
	const int rank = sq / 8;
	const int file = sq % 8;

	bitboard mask = 0ULL;
	for (const auto& d : deltas) {
		int next_rank = rank + d[0];
		int next_file = file + d[1];
		int after_rank = next_rank + d[0];
		int after_file = next_file + d[1];

		// A square is in the mask only if the ray has another square after it
		while (after_rank <= 7 && after_rank >= 0 && after_file <= 7 && after_file >= 0) {
			mask |= 1ULL << (next_rank * 8 + next_file);

			next_rank = after_rank;
			next_file = after_file;
			after_rank += d[0];
			after_file += d[1];
		}
	}

	return mask;
}

bitboard attacks::getSlidingAttack(bitboard blocker, int sq, const std::array<std::array<int, 2>, 4>& deltas) {
	const int rank = sq / 8;
	const int file = sq % 8;

	// Squares a ray passes through: not the last one of the ray and not blocked
	const bitboard passable = getSlidingMask(sq, deltas) & ~blocker;

	bitboard attack_bitboard = 0ULL;
	for (const auto& d : deltas) {
		int next_rank = rank + d[0];
		int next_file = file + d[1];

		if (next_rank > 7 || next_rank < 0 || next_file > 7 || next_file < 0) {
			continue;
		}

		bitboard next_sq = 1ULL << (next_rank * 8 + next_file);
		attack_bitboard |= next_sq;

		// The mask already ends before the edge, so no further board check is needed
		while (passable & next_sq) {
			next_rank += d[0];
			next_file += d[1];
			next_sq = 1ULL << (next_rank * 8 + next_file);
			attack_bitboard |= next_sq;
		}
	}

	return attack_bitboard;
}
