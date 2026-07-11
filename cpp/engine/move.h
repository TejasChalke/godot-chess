#ifndef MOVE_H
#define MOVE_H

class Move {
public:
    enum class MoveType {
        DEFAULT = 0,
        EN_PASSANT,
        TWO_SQUARES,
        CASTLE_KING_SIDE,
        CASTLE_QUEEN_SIDE,
        PROMOTE_QUEEN,
        PROMOTE_ROOK,
        PROMOTE_BISHOP,
        PROMOTE_KNIGHT,
        INVALID
    };

    int start_square;
    int target_square;
    MoveType move_type;

    Move();
    Move(int _start_square, int _target_square, MoveType _move_type);

    static bool is_promotion_move(MoveType _move_type);
};

#endif