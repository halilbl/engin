#include "board.h"
#include "helpers.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>

Board::Board() : Board(START_FEN) {}

Board::Board(std::string_view fen_str) {
	if (!parse_fen(fen_str))
		throw std::invalid_argument("invalid FEN: " + std::string(fen_str));
}

bool Board::parse_fen(std::string_view fen_str) {
	// Fields: placement, side, castling, en passant, halfmove (optional), fullmove (optional).
	// 7th slot catches extra fields.
	std::array<std::string_view, 7> field;
	size_t pos = 0;
	for (std::string_view& f : field) f = helpers::next_field(fen_str, pos);

	const std::string_view placement  = field[0];
	const std::string_view side       = field[1];
	const std::string_view castling   = field[2];
	const std::string_view en_passant = field[3];
	const std::string_view halfmove   = field[4];
	const std::string_view fullmove   = field[5];

	// ---- Checks: the whole FEN is validated here, nothing below this block checks again ----

	// 4-6 fields; fields 1-4 are therefore never empty
	const bool fields_ok = fen_str.size() <= MAX_FEN_LENGTH && !en_passant.empty() && field[6].empty();

	// 8 ranks, each made of '1'-'8' and piece letters covering exactly 8 squares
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

	// "-" or letters from KQkq without duplicates
	bool castling_ok = castling == "-" || castling.find_first_not_of("KQkq") == std::string_view::npos;
	for (size_t i = 0; i < castling.size(); ++i)
		castling_ok &= castling.find(castling[i], i + 1) == std::string_view::npos;

	// "-" or a square on rank 6 if white to move, rank 3 if black to move
	const char ep_rank = (side == "w") ? '6' : '3';
	const bool en_passant_ok = en_passant == "-" ||
		(en_passant.size() == 2 && en_passant[0] >= 'a' && en_passant[0] <= 'h' && en_passant[1] == ep_rank);

	// Missing counters default to 0 and 1
	int halfmove_value = 0;
	int fullmove_value = 1;
	const bool halfmove_ok = halfmove.empty() || (helpers::parse_int(halfmove, halfmove_value) && halfmove_value >= 0);
	const bool fullmove_ok = fullmove.empty() || (helpers::parse_int(fullmove, fullmove_value) && fullmove_value >= 1);

	if (!fields_ok || !placement_ok || !side_ok || !castling_ok || !en_passant_ok || !halfmove_ok || !fullmove_ok)
		return false;

	// ---- Build: input is valid from here on, text becomes typed board state ----

	// Placement: rank 8 -> rank 1, file a -> h
	piece = {};
	color = {};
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
			const bitboard bit = bitboard{ 1 } << helpers::square_index(file, rank);
			const COLOR col = std::isupper(static_cast<unsigned char>(c)) ? COLOR::WHITE : COLOR::BLACK;
			piece[static_cast<size_t>(helpers::piece_from_char(c))] |= bit;
			color[static_cast<size_t>(col)] |= bit;
			++file;
		}
	}

	castling_rights = 0;
	for (const char c : castling) {
		switch (c) { // '-' matches no case
		case 'K': castling_rights |= WHITE_KC; break;
		case 'Q': castling_rights |= WHITE_QC; break;
		case 'k': castling_rights |= BLACK_KC; break;
		case 'q': castling_rights |= BLACK_QC; break;
		}
	}

	turn = (side == "w") ? COLOR::WHITE : COLOR::BLACK;
	en_passant_target_square = (en_passant == "-") ? NO_SQUARE : helpers::square_index(en_passant[0] - 'a', en_passant[1] - '1');
	halfmove_clock = halfmove_value;
	move_count = fullmove_value;
	return true;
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
