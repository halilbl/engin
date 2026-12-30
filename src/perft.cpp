#include "perft.h"
#include "move.h"
#include "movegen.h"

std::uint64_t perft(const Board& board, int depth) {
	if (depth == 0) return 1;

	const MoveList moves = movegen::getLegalMoves(board);
	if (depth == 1) return moves.size();

	std::uint64_t nodes = 0;
	for (const Move& move : moves) {
		Board next = board;
		next.makeMove(move);
		nodes += perft(next, depth - 1);
	}
	return nodes;
}
