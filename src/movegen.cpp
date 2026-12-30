#include "movegen.h"
#include "attacks.h"

#include <algorithm>
#include <bit>

constexpr bitboard FILE_A = 0x0101010101010101ULL;
constexpr bitboard FILE_H = 0x8080808080808080ULL;
constexpr bitboard RANK_3 = 0x0000000000FF0000ULL;
constexpr bitboard RANK_6 = 0x0000FF0000000000ULL;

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

int movegen::getRookIndex(int sq, bitboard occupied) {
	return static_cast<int>(((occupied & ROOK_MASKS[sq]) * ROOK_MAGICS[sq]) >> 52);
}

int movegen::getBishopIndex(int sq, bitboard occupied) {
	return static_cast<int>(((occupied & BISHOP_MASKS[sq]) * BISHOP_MAGICS[sq]) >> 55);
}

bitboard movegen::getWhitePawnAttack(int sq) {
	const bitboard pawn = 1ULL << sq;
	return ((pawn & ~FILE_A) << 7) | ((pawn & ~FILE_H) << 9);
}

bitboard movegen::getBlackPawnAttack(int sq) {
	const bitboard pawn = 1ULL << sq;
	return ((pawn & ~FILE_A) >> 9) | ((pawn & ~FILE_H) >> 7);
}

bool movegen::isAttacked(const Board& board, int sq, COLOR by) {
	const bitboard attackers = board[by];

	if (KNIGHT_ATTACKS[sq] & attackers & board[PIECE::KNIGHT]) return true;
	if (KING_ATTACKS[sq] & attackers & board[PIECE::KING]) return true;

	const bitboard pawn_squares = (by == COLOR::WHITE) ? getBlackPawnAttack(sq) : getWhitePawnAttack(sq);
	if (pawn_squares & attackers & board[PIECE::PAWN]) return true;

	const bitboard occupied = board.occupied();
	const bitboard bishop_attack = BISHOP_ATTACKS[sq][getBishopIndex(sq, occupied)];
	if (bishop_attack & attackers & (board[PIECE::BISHOP] | board[PIECE::QUEEN])) return true;

	const bitboard rook_attack = ROOK_ATTACKS[sq][getRookIndex(sq, occupied)];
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

static void addTargets(const Board& board, PIECE piece, int from, bitboard targets, MoveList& moves) {
	while (targets) {
		const int to = std::countr_zero(targets);
		moves.add(Move(from, to, piece, board.getPieceOn(to)));
		targets &= targets - 1;
	}
}

static void addPromotions(const Board& board, int from, bitboard targets, MoveList& moves) {
	while (targets) {
		const int to = std::countr_zero(targets);
		for (const PIECE promotion : { PIECE::QUEEN, PIECE::ROOK, PIECE::BISHOP, PIECE::KNIGHT })
			moves.add(Move(from, to, PIECE::PAWN, board.getPieceOn(to), promotion));
		targets &= targets - 1;
	}
}

void movegen::generateKnightMoves(const Board& board, MoveList& moves) {
	const bitboard own = board[board.getTurn()];
	bitboard knights = board[PIECE::KNIGHT] & own;

	while (knights) {
		const int from = std::countr_zero(knights);
		addTargets(board, PIECE::KNIGHT, from, KNIGHT_ATTACKS[from] & ~own, moves);
		knights &= knights - 1;
	}
}

void movegen::generateBishopMoves(const Board& board, MoveList& moves) {
	const bitboard own = board[board.getTurn()];
	bitboard bishops = board[PIECE::BISHOP] & own;

	while (bishops) {
		const int from = std::countr_zero(bishops);
		const bitboard attack = BISHOP_ATTACKS[from][getBishopIndex(from, board.occupied())];
		addTargets(board, PIECE::BISHOP, from, attack & ~own, moves);
		bishops &= bishops - 1;
	}
}

void movegen::generateRookMoves(const Board& board, MoveList& moves) {
	const bitboard own = board[board.getTurn()];
	bitboard rooks = board[PIECE::ROOK] & own;

	while (rooks) {
		const int from = std::countr_zero(rooks);
		const bitboard attack = ROOK_ATTACKS[from][getRookIndex(from, board.occupied())];
		addTargets(board, PIECE::ROOK, from, attack & ~own, moves);
		rooks &= rooks - 1;
	}
}

void movegen::generateQueenMoves(const Board& board, MoveList& moves) {
	const bitboard own = board[board.getTurn()];
	bitboard queens = board[PIECE::QUEEN] & own;

	while (queens) {
		const int from = std::countr_zero(queens);
		const bitboard attack = BISHOP_ATTACKS[from][getBishopIndex(from, board.occupied())]
			| ROOK_ATTACKS[from][getRookIndex(from, board.occupied())];
		addTargets(board, PIECE::QUEEN, from, attack & ~own, moves);
		queens &= queens - 1;
	}
}

void movegen::generateKingMoves(const Board& board, MoveList& moves) {
	const bitboard own = board[board.getTurn()];
	const int from = std::countr_zero(board[PIECE::KING] & own);
	addTargets(board, PIECE::KING, from, KING_ATTACKS[from] & ~own, moves);
}

void movegen::generateCastlingMoves(const Board& board, MoveList& moves) {
	constexpr int C1 = 2, E1 = 4, G1 = 6;
	constexpr int C8 = 58, E8 = 60, G8 = 62;
	constexpr bitboard F1_G1 = 0x60ULL, B1_C1_D1 = 0x0EULL;
	constexpr bitboard F8_G8 = F1_G1 << 56, B8_C8_D8 = B1_C1_D1 << 56;

	const bitboard occupied = board.occupied();

	if (board.getTurn() == COLOR::WHITE) {
		if (board.GET_WHITE_KC() && !(occupied & F1_G1)) moves.add(Move(E1, G1, PIECE::KING));
		if (board.GET_WHITE_QC() && !(occupied & B1_C1_D1)) moves.add(Move(E1, C1, PIECE::KING));
	}
	else {
		if (board.GET_BLACK_KC() && !(occupied & F8_G8)) moves.add(Move(E8, G8, PIECE::KING));
		if (board.GET_BLACK_QC() && !(occupied & B8_C8_D8)) moves.add(Move(E8, C8, PIECE::KING));
	}
}

void movegen::generateWhitePawnMoves(const Board& board, MoveList& moves) {
	const bitboard empty = ~board.occupied();
	const int en_passant = board.getEnPassantSquare();
	bitboard pawns = board[PIECE::PAWN] & board[COLOR::WHITE];

	while (pawns) {
		const int from = std::countr_zero(pawns);
		const bitboard one_step = ((1ULL << from) << 8) & empty;
		const bitboard two_steps = ((one_step & RANK_3) << 8) & empty;
		const bitboard attack = getWhitePawnAttack(from);
		const bitboard targets = one_step | two_steps | (attack & board[COLOR::BLACK]);

		if (from / 8 == 6) addPromotions(board, from, targets, moves);
		else addTargets(board, PIECE::PAWN, from, targets, moves);

		if (en_passant != NO_SQUARE && (attack & (1ULL << en_passant)))
			moves.add(Move(from, en_passant, PIECE::PAWN, PIECE::PAWN));

		pawns &= pawns - 1;
	}
}

void movegen::generateBlackPawnMoves(const Board& board, MoveList& moves) {
	const bitboard empty = ~board.occupied();
	const int en_passant = board.getEnPassantSquare();
	bitboard pawns = board[PIECE::PAWN] & board[COLOR::BLACK];

	while (pawns) {
		const int from = std::countr_zero(pawns);
		const bitboard one_step = ((1ULL << from) >> 8) & empty;
		const bitboard two_steps = ((one_step & RANK_6) >> 8) & empty;
		const bitboard attack = getBlackPawnAttack(from);
		const bitboard targets = one_step | two_steps | (attack & board[COLOR::WHITE]);

		if (from / 8 == 1) addPromotions(board, from, targets, moves);
		else addTargets(board, PIECE::PAWN, from, targets, moves);

		if (en_passant != NO_SQUARE && (attack & (1ULL << en_passant)))
			moves.add(Move(from, en_passant, PIECE::PAWN, PIECE::PAWN));

		pawns &= pawns - 1;
	}
}

MoveList movegen::getLegalMoves(const Board& board) {
	MoveList candidates;
	if (board.getTurn() == COLOR::WHITE) generateWhitePawnMoves(board, candidates);
	else generateBlackPawnMoves(board, candidates);
	generateKnightMoves(board, candidates);
	generateBishopMoves(board, candidates);
	generateRookMoves(board, candidates);
	generateQueenMoves(board, candidates);
	generateKingMoves(board, candidates);
	generateCastlingMoves(board, candidates);

	MoveList legal;
	for (const Move& move : candidates)
		if (isLegal(board, move)) legal.add(move);

	return legal;
}
