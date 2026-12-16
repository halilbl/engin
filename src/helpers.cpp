#include "helpers.h"

#include <cctype>
#include <charconv>

std::string_view helpers::next_field(std::string_view s, size_t& pos) {
	while (pos < s.size() && s[pos] == ' ') ++pos;
	const size_t start = pos;
	while (pos < s.size() && s[pos] != ' ') ++pos;
	return s.substr(start, pos - start);
}

bool helpers::parse_int(std::string_view s, int& out) {
	const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
	return !s.empty() && ec == std::errc{} && ptr == s.data() + s.size();
}

PIECE helpers::piece_from_char(char c) {
	switch (std::tolower(static_cast<unsigned char>(c))) {
	case 'p': return PIECE::PAWN;
	case 'n': return PIECE::KNIGHT;
	case 'b': return PIECE::BISHOP;
	case 'r': return PIECE::ROOK;
	case 'q': return PIECE::QUEEN;
	case 'k': return PIECE::KING;
	default:  return PIECE::COUNT;
	}
}