#pragma once

#include "types.h"

#include <string_view>

namespace helpers {
	constexpr int square_index(int file, int rank) { return rank * 8 + file; } //inherently inline

	// Returns the next space-separated field of s starting at pos, empty if none left.
	std::string_view next_field(std::string_view s, size_t& pos);

	bool parse_int(std::string_view s, int& out);

	// Returns PIECE::COUNT if c is not a piece letter.
	PIECE piece_from_char(char c);

}