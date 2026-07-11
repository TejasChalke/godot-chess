#include "evaluator.h"
#include "bot.h"
#include "player.h"
#include "piece.h"
#include "piece_square_table.h"

Evaluator::Evaluator(Bot* bot) {
	this->bot = bot;
}

int Evaluator::evaluate() {
	int eval = 0;
	eval += get_piece_points(bot->player_white, true) - get_piece_points(bot->player_black, false);
	return bot->white_to_play ? eval : -eval;
}

int Evaluator::get_piece_points(Player& player, bool is_white_piece) {
	int points = is_white_piece ? PST::KING_WHITE[player.king_index] : PST::KING_BLACK[player.king_index];

	int square;
	for (int index = 0; index < player.queens.current_count; index++) {
		square = player.queens.piece_position[index];
		points += (is_white_piece ? PST::QUEEN_WHITE[square] : PST::QUEEN_BLACK[square]) + QUEEN_POINTS;
	}
	for (int index = 0; index < player.rooks.current_count; index++) {
		square = player.rooks.piece_position[index];
		points += (is_white_piece ? PST::ROOK_WHITE[square] : PST::ROOK_BLACK[square]) + ROOK_POINTS;
	}
	for (int index = 0; index < player.bishops.current_count; index++) {
		square = player.bishops.piece_position[index];
		points += (is_white_piece ? PST::BISHOP_WHITE[square] : PST::BISHOP_BLACK[square]) + BISHOP_POINTS;
	}
	for (int index = 0; index < player.knights.current_count; index++) {
		square = player.knights.piece_position[index];
		points += (is_white_piece ? PST::KNIGHT_WHITE[square] : PST::KNIGHT_BLACK[square]) + KNIGHT_POINTS;
	}
	for (int index = 0; index < player.pawns.current_count; index++) {
		square = player.pawns.piece_position[index];
		points += (is_white_piece ? PST::PAWN_WHITE[square] : PST::PAWN_BLACK[square]) + PAWN_POINTS;
	}
	return points;
}

int Evaluator::get_piece_value(int piece) {
	int type = piece & Piece::PIECE_MASK;

	switch (type) {
	case Piece::TYPE_QUEEN: return QUEEN_POINTS;
	case Piece::TYPE_ROOK: return ROOK_POINTS;
	case Piece::TYPE_BISHOP: return BISHOP_POINTS;
	case Piece::TYPE_KNIGHT: return KNIGHT_POINTS;
	case Piece::TYPE_PAWN: return PAWN_POINTS;
	default: return 0;
	}
}