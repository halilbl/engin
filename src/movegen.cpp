#include "movegen.h"
#include "attacks.h"

#include <algorithm>
#include <bit>

void movegen::init() {
	// Start points of the random numbers. Any seed gives correct magics, these two were chosen because they need
	// few tries when one sequence runs through all 64 squares. That is why they are outside the loop.
	std::uint64_t rook_seed = 3041;
	std::uint64_t bishop_seed = 3391;

	for (int sq = 0; sq < 64; ++sq) {
		KNIGHT_ATTACKS[sq] = attacks::getLeaperAttack(sq, attacks::KNIGHT_DELTAS);
		KING_ATTACKS[sq] = attacks::getLeaperAttack(sq, attacks::KING_DELTAS);

		ROOK_MASKS[sq] = attacks::getSlidingMask(sq, attacks::ROOK_DELTAS);
		BISHOP_MASKS[sq] = attacks::getSlidingMask(sq, attacks::BISHOP_DELTAS);

		ROOK_MAGICS[sq] = findMagic<4096>(sq, ROOK_MASKS[sq], attacks::ROOK_DELTAS, rook_seed);
		BISHOP_MAGICS[sq] = findMagic<512>(sq, BISHOP_MASKS[sq], attacks::BISHOP_DELTAS, bishop_seed);

		ROOK_ATTACKS[sq] = buildSlidingAttackTable<4096>(sq, ROOK_MASKS[sq], attacks::ROOK_DELTAS, ROOK_MAGICS[sq]);
		BISHOP_ATTACKS[sq] = buildSlidingAttackTable<512>(sq, BISHOP_MASKS[sq], attacks::BISHOP_DELTAS, BISHOP_MAGICS[sq]);
	}
}

std::uint64_t movegen::splitmix64(std::uint64_t& state) {
	state += 0x9E3779B97F4A7C15ULL;

	std::uint64_t z = state;
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
	z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
	return z ^ (z >> 31);
}

template <size_t SLOTS>
bitboard movegen::findMagic(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, std::uint64_t& seed) {
	// Keeps the top 12 bits for 4096 slots, the top 9 bits for 512 slots
	constexpr int shift = 64 - std::countr_zero(SLOTS);

	static std::array<bitboard, SLOTS> dummy; // static: 32 KiB is too much for the stack

	while (true) {
		// Candidate with few bits set, those work far more often
		const bitboard magic = splitmix64(seed) & splitmix64(seed) & splitmix64(seed);
		std::ranges::fill(dummy, 0ULL); // 0 = empty slot, a slider always attacks at least one square

		// Try the candidate on every blocker subset of the mask
		bitboard blocker = 0ULL;
		bool collision = false;
		do {
			const bitboard attack = attacks::getSlidingAttack(blocker, sq, deltas);
			bitboard& slot = dummy[(blocker * magic) >> shift];

			// The slot is already used by a different attack
			collision = slot != 0ULL && slot != attack;
			if (collision) break;

			slot = attack;
			blocker = (blocker - mask) & mask; // next subset, 0 after the last one
		} while (blocker != 0ULL);

		if (!collision) return magic;
	}
}

template <size_t SLOTS>
const std::array<bitboard, SLOTS>& movegen::buildSlidingAttackTable(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, bitboard magic) {
	constexpr int shift = 64 - std::countr_zero(SLOTS);

	static std::array<bitboard, SLOTS> table; // static: 32 KiB is too much for the stack
	table.fill(0ULL);

	// The magic is known to work, so every attack goes straight into its slot
	bitboard blocker = 0ULL;
	do {
		table[(blocker * magic) >> shift] = attacks::getSlidingAttack(blocker, sq, deltas);
		blocker = (blocker - mask) & mask; // next subset, 0 after the last one
	} while (blocker != 0ULL);

	return table;
}
