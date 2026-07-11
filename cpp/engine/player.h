#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include "piece.h"

class Player {
public:
    std::string player_name;
    int color;
    int king_index;

    Piece queens;
    Piece pawns;
    Piece rooks;
    Piece bishops;
    Piece knights;

    int castle_rights; // 0-3 (b11)

    static const int KING_SIDE_CASTLE_MASK = 1;
    static const int QUEEN_SIDE_CASTLE_MASK = 2;
    static const int CASTLE_MASK = 3;

    Player(const std::string& _player_name, int _color);

    int add_piece_from_char(char piece_char, int square);

    bool can_castle() const;
    bool can_castle_king_side() const;
    bool can_castle_queen_side() const;

    void remove_castle_right(int castle_mask);

    void add_piece(int piece, int square);
    void remove_piece(int piece, int square);
    void update_piece(int piece, int start_square, int target_square);
};

#endif