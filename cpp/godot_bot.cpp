#include "godot_bot.h"
#include "engine/util.h"
#include "engine/move.h"

void GodotBot::_bind_methods() {
    ClassDB::bind_method(D_METHOD("setup", "fen", "depth"), &GodotBot::setup);
    ClassDB::bind_method(D_METHOD("get_legal_moves"), &GodotBot::get_legal_moves);
    ClassDB::bind_method(D_METHOD("play_move", "move"), &GodotBot::play_move);
    ClassDB::bind_method(D_METHOD("get_bot_move"), &GodotBot::get_bot_move);
}

GodotBot::GodotBot() {
    bot = nullptr;
}

GodotBot::~GodotBot() {
    if (bot) {
        delete bot;
        bot = nullptr;
    }
}

void GodotBot::setup(String fen, int search_time_in_millis) {
    if (bot) {
        delete bot;
    }

    std::string fen_std = fen.utf8().get_data();

    if (fen_std == "startpos") {
        fen_std = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    }

    bot = new Bot(fen_std, search_time_in_millis);
}

Array GodotBot::get_legal_moves() {
    Array result;

    if (!bot) return result;

    std::vector<Move> moves = bot->move_generator->generate_legal_moves();

    for (const Move& move : moves) {
        std::string m = Util::get_simple_move_notation(
            move.start_square,
            move.target_square,
            move.move_type
        );

        result.append(String(m.c_str()));
    }
    if (moves.size() == 0) {
        std::string m = bot->move_generator->is_checked ? "over" : "draw";
        result.append(String(m.c_str()));
    }

    return result;
}

// Assumes a valid move is passed by only allowing legal moves to be played in the UI
bool GodotBot::play_move(String move_str) {
    if (!bot) return false;

    std::string m = move_str.utf8().get_data();
    if (m.length() < 4) return false;

    Move move_to_play = Util::get_move_from_simple_notation(m);
    bool is_promotion_move = Move::is_promotion_move(move_to_play.move_type);

    if (!is_promotion_move) {
        // Need to determine if EP, 2 squares or castling move
        std::vector<Move> moves = bot->move_generator->generate_legal_moves();
        for (const Move& move : moves) {
            if (move_to_play.start_square == move.start_square && move_to_play.target_square == move.target_square) {
                move_to_play.move_type = move.move_type;
                break;
            }
        }
    }
    bot->make_move(move_to_play, false);

    return false;
}

String GodotBot::get_bot_move() {
    if (!bot) return "none";

    Move best = bot->get_best_move();
    if (best.move_type == Move::MoveType::INVALID) return best.target_square == -1 ? "draw" : "over";

    std::string move_str = Util::get_simple_move_notation(
        best.start_square,
        best.target_square,
        best.move_type
    );

    bot->make_move(best, false);
    return String(move_str.c_str());
}