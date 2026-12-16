#pragma once

// Bottom of the include tree: included by every file, includes no project file.

#include <cstdint>

using bitboard = std::uint64_t;
using nibble = std::uint8_t;

constexpr nibble low(std::uint8_t b) { return b & 0X0F; }
constexpr nibble high(std::uint8_t b) { return (b >> 4) & 0X0F; }

// Squares: a1 = 0, h1 = 7, a8 = 56, h8 = 63 (LSB = sq0, MSB = sq63)
constexpr int NO_SQUARE = -1;

enum class COLOR {
	WHITE, BLACK, COUNT
};

enum class PIECE {
	PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, COUNT
};
