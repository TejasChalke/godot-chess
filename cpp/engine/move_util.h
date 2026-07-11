#ifndef MOVE_UTIL_H
#define MOVE_UTIL_H

#include <vector>

class MoveUtil {
public:
    static const int KING_INDEX = 0;
    static const int KNIGHT_INDEX = 1;

    static const int DIR_LEFT = 0;
    static const int DIR_RIGHT = 1;
    static const int DIR_UP = 2;
    static const int DIR_DOWN = 3;
    static const int DIR_LEFT_UP = 4;
    static const int DIR_LEFT_DOWN = 5;
    static const int DIR_RIGHT_UP = 6;
    static const int DIR_RIGHT_DOWN = 7;

    static const int WHITE_KSC_ROOK = 7;
    static const int WHITE_QSC_ROOK = 0;
    static const int BLACK_KSC_ROOK = 63;
    static const int BLACK_QSC_ROOK = 56;

    static std::vector<std::vector<std::vector<int>>> moves;          // [64][2][...]
    static std::vector<std::vector<std::vector<int>>> sliding_moves;  // [64][8][...]

    static void initialize();
    static bool is_initialized;
};

#endif