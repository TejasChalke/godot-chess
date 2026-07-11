#include "move_data.h"

MoveData::MoveData(int _white_castle_mask,
    int _black_castle_mask,
    int _captured_piece,
    int _ep_square)
    : white_castle_mask(_white_castle_mask),
    black_castle_mask(_black_castle_mask),
    captured_piece(_captured_piece),
    ep_square(_ep_square) {
}