
#include "board.h"
#include "movegen.h"
#include "perft.h"

#include <iostream>

int main()
{
	movegen::init();

	Board board{ "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" };

	board.print_board();

	for (int depth = 1; depth <= 4; ++depth)
		std::cout << "perft " << depth << ": " << perft(board, depth) << '\n';
}

