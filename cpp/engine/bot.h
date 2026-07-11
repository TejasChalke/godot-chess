#ifndef BOT_H
#define BOT_H

#include <vector>
#include <string>
#include <chrono>

#include "player.h"
#include "move.h"
#include "move_data.h"
#include "move_generator.h"
#include "zobrist.h"
#include "transposition_table.h"

class Evaluator;

struct ScoredMove {
    Move move;
    int score;
};

class Bot {

public:
    Player player_white;
    Player player_black;

    int board[64]; // size 64

    bool white_to_play;
    int en_passant_square;
    int half_move_clock;
    int full_move_counter;

    std::vector<MoveData> move_stack;

    MoveGenerator* move_generator;
    const int MIN_VALUE = -1000000;
    const int MAX_VALUE = 1000000;
    const int MIN_EVAL = -100000;
    const int MAX_EVAL = 100000;
    Move best_move;

    Evaluator* evaluator;

    int quiescence_search(int alpha, int beta);

private:
    Zobrist zobrist;
    TranspositionTable tt;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::milliseconds search_time;
    bool search_terminated;

    int max_depth_this_iteration;
    Move best_move_this_iteration;
    const Move INVALID_MOVE = Move();

public:
    Bot();
    Bot(const std::string& fen, int search_time_in_millis);
    ~Bot();

    Move get_best_move();
    int find_best_move(int current_depth, int alpha, int beta);

    void make_move(const Move& move, bool add_to_stack);
    void unmake_move(const Move& move);
    int score_move(const Move& move);
    std::vector<ScoredMove> sort_moves(std::vector<Move>& moves, Move best_move_previous_iteration, Move tt_hash_move);
};

#endif