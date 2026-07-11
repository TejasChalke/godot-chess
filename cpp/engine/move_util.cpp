#include "move_util.h"

std::vector<std::vector<std::vector<int>>> MoveUtil::moves(64, std::vector<std::vector<int>>(2));
std::vector<std::vector<std::vector<int>>> MoveUtil::sliding_moves(64, std::vector<std::vector<int>>(8));
bool MoveUtil::is_initialized = false;

void MoveUtil::initialize() {
    int knight_offsets[8][2] = {
        {2,1},{2,-1},{1,2},{1,-2},
        {-2,1},{-2,-1},{-1,2},{-1,-2}
    };

    for (int square = 0; square < 64; square++) {
        int row = square / 8;
        int col = square % 8;

        // KING
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;

                int r = row + dr;
                int c = col + dc;

                if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                    moves[square][KING_INDEX].push_back(r * 8 + c);
                }
            }
        }

        // KNIGHT
        for (int i = 0; i < 8; i++) {
            int r = row + knight_offsets[i][0];
            int c = col + knight_offsets[i][1];
            if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                moves[square][KNIGHT_INDEX].push_back(r * 8 + c);
            }
        }

        // SLIDING
        for (int d = 1; d < 8; d++) {
            if (row + d < 8) sliding_moves[square][DIR_UP].push_back((row + d) * 8 + col);
            if (row - d >= 0) sliding_moves[square][DIR_DOWN].push_back((row - d) * 8 + col);
            if (col + d < 8) sliding_moves[square][DIR_RIGHT].push_back(row * 8 + col + d);
            if (col - d >= 0) sliding_moves[square][DIR_LEFT].push_back(row * 8 + col - d);

            if (row + d < 8 && col - d >= 0)
                sliding_moves[square][DIR_LEFT_UP].push_back((row + d) * 8 + col - d);

            if (row + d < 8 && col + d < 8)
                sliding_moves[square][DIR_RIGHT_UP].push_back((row + d) * 8 + col + d);

            if (row - d >= 0 && col - d >= 0)
                sliding_moves[square][DIR_LEFT_DOWN].push_back((row - d) * 8 + col - d);

            if (row - d >= 0 && col + d < 8)
                sliding_moves[square][DIR_RIGHT_DOWN].push_back((row - d) * 8 + col + d);
        }
    }
    is_initialized = true;
}