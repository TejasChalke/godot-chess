#ifndef MOVE_GENERATOR_H
#define MOVE_GENERATOR_H

#include <vector>
#include <cstdint>

#include "move.h"
#include "piece.h"
#include "player.h"
#include "vec2i.h"

class Bot;

class MoveGenerator {
private:
    Bot* _bot;

    Player* player;
    Player* opponent;

    bool is_double_checked;

public:
    MoveGenerator(Bot* bot);

    std::vector<Move> generate_legal_moves();
    std::vector<Move> generate_legal_moves(bool captrues_only);

    // Bitboards TODO: move to private
    uint64_t attack_mask;
    uint64_t check_mask;
    uint64_t pin_mask;

    bool is_checked;

private:
    void generate_attack_mask();
    void add_sliding_piece_attack_mask(Piece& piece, int dir_start, int dir_end);

    void get_sliding_moves(const Piece& piece, int dir_start, int dir_end, std::vector<Move>& legal_moves, bool captures_only);

    bool can_capture_en_passant(int square);

    bool is_square_attacked(int square);
    bool is_square_pinned(int square);
    bool is_blocking_check(int square);

    bool is_moving_along_pin(int king_index, int start, int target);

    // helpers
    static int sign(int x);
    Vec2i get_direction(int from, int to);
    Vec2i to_row_col(int index);
};

#endif