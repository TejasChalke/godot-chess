#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "bot.h"

class Evaluator {
private:
	Bot* bot;
	int get_piece_points(Player& player, bool is_white_piece);

public:
	Evaluator(Bot* bot);
	int evaluate();
	static int get_piece_value(int piece);

	static const int QUEEN_POINTS = 900;
	static const int ROOK_POINTS = 500;
	static const int BISHOP_POINTS = 320;
	static const int KNIGHT_POINTS = 300;
	static const int PAWN_POINTS = 100;
};

#endif