#include "move.h"

Move::Move() : start_square(-2), target_square(-2), move_type(MoveType::INVALID) {
}

Move::Move(int _start_square, int _target_square, MoveType _move_type)
    : start_square(_start_square),
    target_square(_target_square),
    move_type(_move_type) {
}

bool Move::is_promotion_move(MoveType _move_type) {
    return _move_type == MoveType::PROMOTE_QUEEN ||
        _move_type == MoveType::PROMOTE_ROOK ||
        _move_type == MoveType::PROMOTE_BISHOP ||
        _move_type == MoveType::PROMOTE_KNIGHT;
}