#ifndef MOVE_DATA_H
#define MOVE_DATA_H

class MoveData {
public:
    int white_castle_mask;
    int black_castle_mask;
    int captured_piece;
    int ep_square;

    MoveData(int _white_castle_mask,
        int _black_castle_mask,
        int _captured_piece,
        int _ep_square);
};

#endif