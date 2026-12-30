#pragma once

#include "types.h"
#include "move.h"
#include "board.h"

#include <array>

namespace movegen {
	inline std::array<bitboard, 64> KNIGHT_ATTACKS;
	inline std::array<bitboard, 64> KING_ATTACKS;

	inline std::array<bitboard, 64> ROOK_MASKS;
	inline std::array<bitboard, 64> BISHOP_MASKS;

	inline std::array<bitboard, 64> ROOK_MAGICS;
	inline std::array<bitboard, 64> BISHOP_MAGICS;

	inline std::array<std::array<bitboard, 4096>, 64> ROOK_ATTACKS;
	inline std::array<std::array<bitboard, 512>, 64> BISHOP_ATTACKS;

	void init();

	std::uint64_t splitmix64(std::uint64_t& state);

	template <size_t SLOTS>
	bitboard findMagic(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, std::uint64_t& seed);

	template <size_t SLOTS>
	const std::array<bitboard, SLOTS>& buildSlidingAttackTable(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, bitboard magic);

	bool isAttacked(const Board& board, int sq, COLOR by);

	bool isLegal(const Board& board, const Move& move);
}
