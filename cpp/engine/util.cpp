#include "util.h"
#include "move.h"
#include "piece.h"
#include <string>
#include <iostream>

uint64_t Util::SQUARE_MASKS[64];
bool Util::is_initialized = false;

void Util::initialize() {
    for (int i = 0; i < 64; i++) {
        SQUARE_MASKS[i] = 1ULL << i;
    }
    is_initialized = true;
}

int Util::get_square_from_notation(const std::string& notation) {
    if (notation.length() != 2 || !(notation[0] >= 'a' && notation[0] <= 'h') || !(notation[1] >= '1' && notation[1] <= '8')) {
        std::cout << "Invalid notation: " << notation << std::endl;
        return -1;
    }

    return (notation[0] - 'a') + (notation[1] - '1') * 8;
}

int Util::get_square(int row, int col) {
    return row * 8 + col;
}

bool Util::is_own_piece(int player_color, int piece) {
    return player_color == (piece & Piece::COLOR_MASK);
}

bool Util::is_opponent_piece(int player_color, int piece) {
    return piece != 0 && !is_own_piece(player_color, piece);
}

std::string Util::get_simple_move_notation(int start_square, int target_square, Move::MoveType move_type) {
    int row = start_square / 8;
    int col = start_square % 8;

    std::string notation;
    notation += (char)('a' + col);
    notation += (char)('1' + row);

    row = target_square / 8;
    col = target_square % 8;

    notation += (char)('a' + col);
    notation += (char)('1' + row);
    if (move_type == Move::MoveType::PROMOTE_QUEEN) notation += 'q';
    else if (move_type == Move::MoveType::PROMOTE_ROOK) notation += 'r';
    else if (move_type == Move::MoveType::PROMOTE_BISHOP) notation += 'b';
    else if (move_type == Move::MoveType::PROMOTE_KNIGHT) notation += 'n';

    return notation;
}

Move Util::get_move_from_simple_notation(std::string move_notation) {
    Move move = Move();
    int start = get_square_from_notation(move_notation.substr(0, 2));
    int target = get_square_from_notation(move_notation.substr(2, 2));
    if (start == -1 || target == -1 || move_notation.length() > 5) return move;

    Move::MoveType move_type = Move::MoveType::DEFAULT;
    if (move_notation.length() == 5) {
        switch (move_notation[4]) {
        case 'q':
            move_type = Move::MoveType::PROMOTE_QUEEN;
            break;
        case 'r':
            move_type = Move::MoveType::PROMOTE_ROOK;
            break;
        case 'b':
            move_type = Move::MoveType::PROMOTE_BISHOP;
            break;
        case 'n':
            move_type = Move::MoveType::PROMOTE_KNIGHT;
            break;
        default:
            move_type = Move::MoveType::INVALID;
        }
    }
    move.start_square = start;
    move.target_square = target;
    move.move_type = move_type;
    return move;
}