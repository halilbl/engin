#pragma once

#include "types.h"
#include "board.h"

#include <array>

namespace movegen {
	// [square] -> attacked squares
	inline std::array<bitboard, 64> KNIGHT_ATTACKS;
	inline std::array<bitboard, 64> KING_ATTACKS;

	// [square] -> blocker mask
	inline std::array<bitboard, 64> ROOK_MASKS;
	inline std::array<bitboard, 64> BISHOP_MASKS;

	// [square] -> magic number
	inline std::array<bitboard, 64> ROOK_MAGICS;
	inline std::array<bitboard, 64> BISHOP_MAGICS;

	// [square][magic index of the blockers] -> attacked squares
	inline std::array<std::array<bitboard, 4096>, 64> ROOK_ATTACKS;
	inline std::array<std::array<bitboard, 512>, 64> BISHOP_ATTACKS;

	// Fills every table above. Call once at program start, before the tables are used.
	void init();

	// SplitMix64 random number generator, moves state forward
	std::uint64_t splitmix64(std::uint64_t& state);

	// Both: slider on sq (0-63). mask: blocker mask of sq, deltas: ROOK_DELTAS or BISHOP_DELTAS
	// SLOTS: 4096 for a rook, 512 for a bishop. Defined in movegen.cpp, so only usable there.

	// Finds a magic number: tries random candidates on a dummy table until one fills it without a collision.
	template <size_t SLOTS>
	bitboard findMagic(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, std::uint64_t& seed);

	// Returns the attack table of sq: the attack of every blocker subset, in the slot magic gives it.
	// The next call overwrites the returned table, so copy it.
	template <size_t SLOTS>
	const std::array<bitboard, SLOTS>& buildSlidingAttackTable(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, bitboard magic);

	// Is sq (0-63) attacked by a piece of color by? What stands on sq itself does not matter.
	// occupied: the squares that block sliders, normally board.occupied(). Leave the king out to test its escape squares.
	bool isAttacked(const Board& board, int sq, COLOR by, bitboard occupied);
}
