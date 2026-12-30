#include "move.h"

#include <cstdlib>

Move::Move(int from, int to, PIECE piece, PIECE captured, PIECE promotion)
	: from(from), to(to), piece(piece), captured(captured), promotion(promotion) {}

int Move::getFrom() const { return from; }
int Move::getTo() const { return to; }
PIECE Move::getPiece() const { return piece; }
PIECE Move::getCaptured() const { return captured; }
PIECE Move::getPromotion() const { return promotion; }

bool Move::isCastling() const {
	return piece == PIECE::KING && std::abs(to - from) == 2;
}
