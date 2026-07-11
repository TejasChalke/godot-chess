#ifndef PIECE_H
#define PIECE_H

#include <vector>
#include "move.h"

class Piece {
public:
    // Piece types (bit masks)
    static const int TYPE_KING = 1; // 001
    static const int TYPE_QUEEN = 2; // 010
    static const int TYPE_PAWN = 3; // 011
    static const int TYPE_ROOK = 4; // 100
    static const int TYPE_BISHOP = 5; // 101
    static const int TYPE_KNIGHT = 6; // 110
    static const int PIECE_MASK = 7; // 111

    // Colors (bit masks)
    static const int COLOR_WHITE = 8;   // 01000
    static const int COLOR_BLACK = 16;  // 10000
    static const int COLOR_MASK = 24;  // 11000

    int max_count;
    std::vector<int> piece_board;     // size 64
    std::vector<int> piece_position;  // size max_count
    int current_count;

    Piece(int count);

    void add_piece(int square);
    void remove_piece(int square);
    void update_piece(int start_square, int target_square);

    static int get_promotion_piece(Move::MoveType move_type);

    static bool is_pawn(int piece);
    static bool is_rook_or_queen(int piece);
};

#endif