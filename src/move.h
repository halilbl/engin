#pragma once

#include "types.h"

class Move {
private:
	int from = NO_SQUARE;
	int to = NO_SQUARE;
	PIECE piece = PIECE::COUNT;
	PIECE captured = PIECE::COUNT;
	PIECE promotion = PIECE::COUNT;

public:
	Move() = default;
	Move(int from, int to, PIECE piece, PIECE captured = PIECE::COUNT, PIECE promotion = PIECE::COUNT);

	int getFrom() const;
	int getTo() const;
	PIECE getPiece() const;
	PIECE getCaptured() const;
	PIECE getPromotion() const;

	bool isCastling() const;
};
