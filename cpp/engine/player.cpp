#include "player.h"
#include <iostream>

Player::Player(const std::string& _player_name, int _color)
    : player_name(_player_name),
    color(_color),
    king_index(-1),
    queens(9),
    pawns(8),
    rooks(10),
    bishops(10),
    knights(10),
    castle_rights(0) {
}

int Player::add_piece_from_char(char piece_char, int square) {
    int piece_type = 0;

    switch (piece_char) {
    case 'q': case 'Q':
        queens.add_piece(square);
        piece_type = Piece::TYPE_QUEEN;
        break;
    case 'p': case 'P':
        pawns.add_piece(square);
        piece_type = Piece::TYPE_PAWN;
        break;
    case 'r': case 'R':
        rooks.add_piece(square);
        piece_type = Piece::TYPE_ROOK;
        break;
    case 'b': case 'B':
        bishops.add_piece(square);
        piece_type = Piece::TYPE_BISHOP;
        break;
    case 'n': case 'N':
        knights.add_piece(square);
        piece_type = Piece::TYPE_KNIGHT;
        break;
    default:
        std::cout << "Player.add_piece_from_char() :: Invalid character : "
            << piece_char << " for square : " << square << std::endl;
        break;
    }

    return piece_type;
}

bool Player::can_castle() const {
    return castle_rights != 0;
}

bool Player::can_castle_king_side() const {
    return (castle_rights & KING_SIDE_CASTLE_MASK) != 0;
}

bool Player::can_castle_queen_side() const {
    return (castle_rights & QUEEN_SIDE_CASTLE_MASK) != 0;
}

void Player::remove_castle_right(int castle_mask) {
    castle_rights &= ~castle_mask;
}

void Player::add_piece(int piece, int square) {
    int piece_mask = piece & Piece::PIECE_MASK;

    switch (piece_mask) {
    case Piece::TYPE_QUEEN:
        queens.add_piece(square);
        break;
    case Piece::TYPE_ROOK:
        rooks.add_piece(square);
        break;
    case Piece::TYPE_BISHOP:
        bishops.add_piece(square);
        break;
    case Piece::TYPE_KNIGHT:
        knights.add_piece(square);
        break;
    case Piece::TYPE_PAWN:
        pawns.add_piece(square);
        break;
    }
}

void Player::remove_piece(int piece, int square) {
    int piece_mask = piece & Piece::PIECE_MASK;

    switch (piece_mask) {
    case Piece::TYPE_QUEEN:
        queens.remove_piece(square);
        break;
    case Piece::TYPE_ROOK:
        rooks.remove_piece(square);
        break;
    case Piece::TYPE_BISHOP:
        bishops.remove_piece(square);
        break;
    case Piece::TYPE_KNIGHT:
        knights.remove_piece(square);
        break;
    case Piece::TYPE_PAWN:
        pawns.remove_piece(square);
        break;
    }
}

void Player::update_piece(int piece, int start_square, int target_square) {
    int piece_mask = piece & Piece::PIECE_MASK;

    switch (piece_mask) {
    case Piece::TYPE_QUEEN:
        queens.update_piece(start_square, target_square);
        break;
    case Piece::TYPE_ROOK:
        rooks.update_piece(start_square, target_square);
        break;
    case Piece::TYPE_BISHOP:
        bishops.update_piece(start_square, target_square);
        break;
    case Piece::TYPE_KNIGHT:
        knights.update_piece(start_square, target_square);
        break;
    case Piece::TYPE_PAWN:
        pawns.update_piece(start_square, target_square);
        break;
    }
}