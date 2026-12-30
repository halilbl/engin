#pragma once

#include "types.h"
#include "move.h"

#include <array>
#include <string_view>

constexpr int MAX_FEN_LENGTH = 90;
constexpr std::string_view START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

class Board {
private:
	static constexpr nibble WHITE_QC = 1 << 3;
	static constexpr nibble WHITE_KC = 1 << 2;
	static constexpr nibble BLACK_QC = 1 << 1;
	static constexpr nibble BLACK_KC = 1 << 0;

	std::array<bitboard, static_cast<size_t>(PIECE::COUNT)> piece;
	std::array<bitboard, static_cast<size_t>(COLOR::COUNT)> color;

	nibble castling_rights;

	int move_count;
	int halfmove_clock;
	COLOR turn;
	int en_passant_target_square;

	void putPiece(PIECE p, COLOR c, int sq);
	void removePiece(PIECE p, COLOR c, int sq);

	bool isPawnBeside(int sq, COLOR c) const;

public:
	bitboard operator[](PIECE p) const {
		return piece[static_cast<size_t>(p)];
	}

	bitboard operator[](COLOR c) const {
		return color[static_cast<size_t>(c)];
	}

	bitboard occupied() const {
		return color[static_cast<size_t>(COLOR::WHITE)] | color[static_cast<size_t>(COLOR::BLACK)];
	}

	constexpr COLOR getTurn() const { return turn; }
	constexpr int getEnPassantSquare() const { return en_passant_target_square; }

	constexpr bool GET_WHITE_QC() const { return castling_rights & WHITE_QC; }
	constexpr bool GET_WHITE_KC() const { return castling_rights & WHITE_KC; }

	constexpr bool GET_BLACK_QC() const { return castling_rights & BLACK_QC; }
	constexpr bool GET_BLACK_KC() const { return castling_rights & BLACK_KC; }

	PIECE getPieceOn(int sq) const;

	bool parse_fen(std::string_view fen_str);

	void makeMove(const Move& move);

	void print_board() const;

	Board();
	explicit Board(std::string_view fen_str);
};
