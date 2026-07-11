#include "piece.h"

Piece::Piece(int count)
    : max_count(count),
    piece_board(64, 0),
    piece_position(count, 0),
    current_count(0) {
}

void Piece::add_piece(int square) {
    piece_position[current_count] = square;
    piece_board[square] = current_count;
    current_count++;
}

void Piece::remove_piece(int square) {
    current_count--;

    int piece_to_remove_index = piece_board[square];
    int last_piece_square = piece_position[current_count];

    piece_board[last_piece_square] = piece_to_remove_index;
    piece_position[piece_to_remove_index] = last_piece_square;
}

void Piece::update_piece(int start_square, int target_square) {
    int piece_index = piece_board[start_square];
    piece_position[piece_index] = target_square;
    piece_board[target_square] = piece_index;
}

int Piece::get_promotion_piece(Move::MoveType move_type) {
    int piece = 0;

    switch (move_type) {
    case Move::MoveType::PROMOTE_QUEEN:
        piece = TYPE_QUEEN;
        break;
    case Move::MoveType::PROMOTE_ROOK:
        piece = TYPE_ROOK;
        break;
    case Move::MoveType::PROMOTE_BISHOP:
        piece = TYPE_BISHOP;
        break;
    case Move::MoveType::PROMOTE_KNIGHT:
        piece = TYPE_KNIGHT;
        break;
    default:
        break;
    }

    return piece;
}

bool Piece::is_pawn(int piece) {
    return (PIECE_MASK & piece) == TYPE_PAWN;
}

bool Piece::is_rook_or_queen(int piece) {
    int piece_mask = PIECE_MASK & piece;
    return piece_mask == TYPE_ROOK || piece_mask == TYPE_QUEEN;
}