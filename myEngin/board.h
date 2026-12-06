#pragma once

#include "types.h"

#include <string>

constexpr int MAX_FEN_LENGTH = 90;

class Board {
private:
	std::array<bitboard, static_cast<size_t>(PIECE::COUNT)> piece;
	std::array<bitboard, static_cast<size_t>(COLOR::COUNT)> color;
	
	nibble castling_rights; //always use lower end

	std::string fen;
	int move_count;
	COLOR turn;
	int en_passant_target_square;
		
public:
	bitboard operator[](PIECE p) const {
		return piece[static_cast<size_t>(p)];
	}

	bitboard operator[](COLOR c) const {
		return color[static_cast<size_t>(c)];
	}

	constexpr bool GET_WHITE_QC() { return (castling_rights >> 3) & 1; }
	constexpr bool GET_WHITE_KC() { return (castling_rights >> 2) & 1; }

	constexpr bool GET_BLACK_QC() { return (castling_rights >> 1) & 1; }
	constexpr bool GET_BLACK_KC() { return castling_rights & 1; }

	Board();
	Board(std::string fen);
};