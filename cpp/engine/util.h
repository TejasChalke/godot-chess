#ifndef UTIL_H
#define UTIL_H

#include <cstdint>
#include <string>

#include "move.h"

class Util {

public:
    static bool is_initialized;
    static void initialize();
    static uint64_t SQUARE_MASKS[64];

    static int get_square_from_notation(const std::string& notation);
    static int get_square(int row, int col);
    static bool is_own_piece(int player_color, int piece);
    static bool is_opponent_piece(int player_color, int piece);
    static std::string get_simple_move_notation(int start_square, int target_square, Move::MoveType move_type);
    static Move get_move_from_simple_notation(std::string move_notation);
};

#endif