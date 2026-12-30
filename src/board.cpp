#include "board.h"
#include "helpers.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

constexpr int A1 = 0, E1 = 4, H1 = 7;
constexpr int A8 = 56, E8 = 60, H8 = 63;

Board::Board() : Board(START_FEN) {}

Board::Board(std::string_view fen_str) {
	if (!parse_fen(fen_str))
		throw std::invalid_argument("invalid FEN: " + std::string(fen_str));
}

bool Board::parse_fen(std::string_view fen_str) {
	std::array<std::string_view, 7> field;
	size_t pos = 0;
	for (std::string_view& f : field) f = helpers::next_field(fen_str, pos);

	const std::string_view placement  = field[0];
	const std::string_view side       = field[1];
	const std::string_view castling   = field[2];
	const std::string_view en_passant = field[3];
	const std::string_view halfmove   = field[4];
	const std::string_view fullmove   = field[5];

	const bool fields_ok = fen_str.size() <= MAX_FEN_LENGTH && !en_passant.empty() && field[6].empty();

	bool placement_ok = std::ranges::count(placement, '/') == 7;
	int width = 0;
	for (const char c : placement) {
		if (c == '/') {
			placement_ok &= width == 8;
			width = 0;
			continue;
		}
		const bool empty_squares = c >= '1' && c <= '8';
		placement_ok &= empty_squares || helpers::piece_from_char(c) != PIECE::COUNT;
		width += empty_squares ? c - '0' : 1;
	}
	placement_ok &= width == 8;

	const bool side_ok = side == "w" || side == "b";

	bool castling_ok = castling == "-" || castling.find_first_not_of("KQkq") == std::string_view::npos;
	for (size_t i = 0; i < castling.size(); ++i)
		castling_ok &= castling.find(castling[i], i + 1) == std::string_view::npos;

	const char ep_rank = (side == "w") ? '6' : '3';
	const bool en_passant_ok = en_passant == "-" ||
		(en_passant.size() == 2 && en_passant[0] >= 'a' && en_passant[0] <= 'h' && en_passant[1] == ep_rank);

	int halfmove_value = 0;
	int fullmove_value = 1;
	const bool halfmove_ok = halfmove.empty() || (helpers::parse_int(halfmove, halfmove_value) && halfmove_value >= 0);
	const bool fullmove_ok = fullmove.empty() || (helpers::parse_int(fullmove, fullmove_value) && fullmove_value >= 1);

	if (!fields_ok || !placement_ok || !side_ok || !castling_ok || !en_passant_ok || !halfmove_ok || !fullmove_ok)
		return false;

	if (std::ranges::count(placement, 'K') != 1 || std::ranges::count(placement, 'k') != 1)
		return false;

	std::array<char, 64> letters{};
	int rank = 7, file = 0;
	for (const char c : placement) {
		if (c == '/') {
			--rank;
			file = 0;
		}
		else if (c >= '1' && c <= '8') {
			file += c - '0';
		}
		else {
			letters[helpers::square_index(file, rank)] = c;
			++file;
		}
	}

	for (const char c : castling) {
		if (c == 'K' && (letters[E1] != 'K' || letters[H1] != 'R')) return false;
		if (c == 'Q' && (letters[E1] != 'K' || letters[A1] != 'R')) return false;
		if (c == 'k' && (letters[E8] != 'k' || letters[H8] != 'r')) return false;
		if (c == 'q' && (letters[E8] != 'k' || letters[A8] != 'r')) return false;
	}

	piece = {};
	color = {};
	for (int sq = 0; sq < 64; ++sq) {
		const char c = letters[sq];
		if (c == 0) continue;
		putPiece(helpers::piece_from_char(c), std::isupper(static_cast<unsigned char>(c)) ? COLOR::WHITE : COLOR::BLACK, sq);
	}

	castling_rights = 0;
	for (const char c : castling) {
		switch (c) {
		case 'K': castling_rights |= WHITE_KC; break;
		case 'Q': castling_rights |= WHITE_QC; break;
		case 'k': castling_rights |= BLACK_KC; break;
		case 'q': castling_rights |= BLACK_QC; break;
		}
	}

	turn = (side == "w") ? COLOR::WHITE : COLOR::BLACK;
	halfmove_clock = halfmove_value;
	move_count = fullmove_value;

	en_passant_target_square = NO_SQUARE;
	if (en_passant != "-") {
		const int target = helpers::square_index(en_passant[0] - 'a', en_passant[1] - '1');
		const int pushed_pawn = (turn == COLOR::WHITE) ? target - 8 : target + 8;
		const char enemy_pawn = (turn == COLOR::WHITE) ? 'p' : 'P';

		if (letters[target] == 0 && letters[pushed_pawn] == enemy_pawn && isPawnBeside(pushed_pawn, turn))
			en_passant_target_square = target;
	}

	return true;
}

void Board::putPiece(PIECE p, COLOR c, int sq) {
	piece[static_cast<size_t>(p)] |= 1ULL << sq;
	color[static_cast<size_t>(c)] |= 1ULL << sq;
}

void Board::removePiece(PIECE p, COLOR c, int sq) {
	piece[static_cast<size_t>(p)] &= ~(1ULL << sq);
	color[static_cast<size_t>(c)] &= ~(1ULL << sq);
}

bool Board::isPawnBeside(int sq, COLOR c) const {
	const bitboard pawns = (*this)[PIECE::PAWN] & (*this)[c];
	const bool left = sq % 8 != 0 && (pawns & (1ULL << (sq - 1)));
	const bool right = sq % 8 != 7 && (pawns & (1ULL << (sq + 1)));
	return left || right;
}

PIECE Board::getPieceOn(int sq) const {
	for (size_t p = 0; p < piece.size(); ++p)
		if (piece[p] & (1ULL << sq)) return static_cast<PIECE>(p);

	return PIECE::COUNT;
}

void Board::makeMove(const Move& move) {
	const int from = move.getFrom();
	const int to = move.getTo();
	const COLOR enemy = (turn == COLOR::WHITE) ? COLOR::BLACK : COLOR::WHITE;

	if (move.getCaptured() != PIECE::COUNT) {
		int captured_sq = to;

		if (move.getPiece() == PIECE::PAWN && to == en_passant_target_square)
			captured_sq = (turn == COLOR::WHITE) ? to - 8 : to + 8;

		removePiece(move.getCaptured(), enemy, captured_sq);
	}

	removePiece(move.getPiece(), turn, from);
	if (move.getPromotion() == PIECE::COUNT) putPiece(move.getPiece(), turn, to);
	else putPiece(move.getPromotion(), turn, to);

	if (move.isCastling()) {
		const bool king_side = to > from;
		removePiece(PIECE::ROOK, turn, king_side ? from + 3 : from - 4);
		putPiece(PIECE::ROOK, turn, (from + to) / 2);
	}

	for (const int sq : { from, to }) {
		if (sq == E1 || sq == A1) castling_rights &= ~WHITE_QC;
		if (sq == E1 || sq == H1) castling_rights &= ~WHITE_KC;
		if (sq == E8 || sq == A8) castling_rights &= ~BLACK_QC;
		if (sq == E8 || sq == H8) castling_rights &= ~BLACK_KC;
	}

	const bool double_push = move.getPiece() == PIECE::PAWN && std::abs(to - from) == 16;
	en_passant_target_square = (double_push && isPawnBeside(to, enemy)) ? (from + to) / 2 : NO_SQUARE;

	++halfmove_clock;
	if (move.getCaptured() != PIECE::COUNT || move.getPiece() == PIECE::PAWN) halfmove_clock = 0;

	if (turn == COLOR::BLACK) ++move_count;

	turn = enemy;
}

void Board::print_board() const {
	constexpr std::string_view piece_chars = "pnbrqk"; 
	constexpr std::string_view separator = "  +---+---+---+---+---+---+---+---+\n";

	std::cout << separator;
	for (int rank = 7; rank >= 0; --rank) {
		std::cout << rank + 1 << ' ';
		for (int file = 0; file < 8; ++file) {
			const bitboard bit = bitboard{ 1 } << helpers::square_index(file, rank);
			char c = ' ';
			for (size_t p = 0; p < piece.size(); ++p)
				if (piece[p] & bit) c = piece_chars[p];
			if (color[static_cast<size_t>(COLOR::WHITE)] & bit) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
			std::cout << "| " << c << ' ';
		}
		std::cout << "|\n" << separator;
	}
	std::cout << "    a   b   c   d   e   f   g   h\n";
}
