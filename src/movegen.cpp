#include "movegen.h"
#include "attacks.h"

#include <algorithm>
#include <bit>

void movegen::init() {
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
	constexpr int shift = 64 - std::countr_zero(SLOTS);

	static std::array<bitboard, SLOTS> dummy;

	while (true) {
		const bitboard magic = splitmix64(seed) & splitmix64(seed) & splitmix64(seed);
		std::ranges::fill(dummy, 0ULL);

		bitboard blocker = 0ULL;
		bool collision = false;
		do {
			const bitboard attack = attacks::getSlidingAttack(blocker, sq, deltas);
			bitboard& slot = dummy[(blocker * magic) >> shift];

			collision = slot != 0ULL && slot != attack;
			if (collision) break;

			slot = attack;
			blocker = (blocker - mask) & mask;
		} while (blocker != 0ULL);

		if (!collision) return magic;
	}
}

template <size_t SLOTS>
const std::array<bitboard, SLOTS>& movegen::buildSlidingAttackTable(int sq, bitboard mask, const std::array<std::array<int, 2>, 4>& deltas, bitboard magic) {
	constexpr int shift = 64 - std::countr_zero(SLOTS);

	static std::array<bitboard, SLOTS> table;
	table.fill(0ULL);

	bitboard blocker = 0ULL;
	do {
		table[(blocker * magic) >> shift] = attacks::getSlidingAttack(blocker, sq, deltas);
		blocker = (blocker - mask) & mask;
	} while (blocker != 0ULL);

	return table;
}

bool movegen::isAttacked(const Board& board, int sq, COLOR by) {
	const bitboard attackers = board[by];

	if (KNIGHT_ATTACKS[sq] & attackers & board[PIECE::KNIGHT]) return true;
	if (KING_ATTACKS[sq] & attackers & board[PIECE::KING]) return true;

	constexpr bitboard FILE_A = 0x0101010101010101ULL;
	constexpr bitboard FILE_H = 0x8080808080808080ULL;
	const bitboard target = 1ULL << sq;
	const bitboard pawn_squares = (by == COLOR::WHITE)
		? ((target & ~FILE_A) >> 9) | ((target & ~FILE_H) >> 7)
		: ((target & ~FILE_A) << 7) | ((target & ~FILE_H) << 9);
	if (pawn_squares & attackers & board[PIECE::PAWN]) return true;

	const bitboard occupied = board.occupied();
	const bitboard bishop_attack = BISHOP_ATTACKS[sq][((occupied & BISHOP_MASKS[sq]) * BISHOP_MAGICS[sq]) >> 55];
	if (bishop_attack & attackers & (board[PIECE::BISHOP] | board[PIECE::QUEEN])) return true;

	const bitboard rook_attack = ROOK_ATTACKS[sq][((occupied & ROOK_MASKS[sq]) * ROOK_MAGICS[sq]) >> 52];
	return rook_attack & attackers & (board[PIECE::ROOK] | board[PIECE::QUEEN]);
}

bool movegen::isLegal(const Board& board, const Move& move) {
	const COLOR us = board.getTurn();
	const COLOR enemy = (us == COLOR::WHITE) ? COLOR::BLACK : COLOR::WHITE;

	if (move.isCastling()) {
		const int passed_sq = (move.getFrom() + move.getTo()) / 2;
		if (isAttacked(board, move.getFrom(), enemy) || isAttacked(board, passed_sq, enemy)) return false;
	}

	Board next = board;
	next.makeMove(move);
	const int king_sq = std::countr_zero(next[PIECE::KING] & next[us]);
	return !isAttacked(next, king_sq, enemy);
}
