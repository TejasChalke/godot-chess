#include <iostream>
#include <string>
#include <chrono>
#include <cstdio>

#include "bot.h"
#include "util.h"
#include "move.h"
#include "piece.h"

void display_board(int board[64]) {
    for (int r = 7; r >= 0; r--) {
        printf("%2c ", (char)('1' + r));
        for (int c = 0; c < 8; c++) {
            char piece_char = '.';
            if (board[r * 8 + c]) {
                int piece_mask = board[r * 8 + c] & Piece::PIECE_MASK;
                if (piece_mask == Piece::TYPE_KING) piece_char = 'K';
                else if (piece_mask == Piece::TYPE_QUEEN) piece_char = 'Q';
                else if (piece_mask == Piece::TYPE_ROOK) piece_char = 'R';
                else if (piece_mask == Piece::TYPE_BISHOP) piece_char = 'B';
                else if (piece_mask == Piece::TYPE_KNIGHT) piece_char = 'N';
                else piece_char = 'P';
                if ((board[r * 8 + c] & Piece::COLOR_BLACK) != 0) piece_char = (char)(piece_char + 32);
            }
            printf("%2c ", piece_char);
        }
        std::cout << std::endl;
    }
    printf("%2c ", ' ');
    for (int c = 0; c < 8; c++) {
        printf("%2c ", (char)('a' + c));
    }
    std::cout << std::endl;
}

void display_mask(uint64_t mask_to_display, char display_char) {
    for (int r = 7; r >= 0; r--) {
        for (int c = 0; c < 8; c++) {
            uint64_t mask = 1ULL << (r * 8 + c);
            bool attacked = (mask_to_display & mask);
            char ch = attacked != 0 ? display_char : '.';
            printf("%2c ", ch);
        }
        std::cout << std::endl;
    }
}

// PERFT function
uint64_t perft(Bot& bot, int depth) {
    if (depth == 0) return 1ULL;
    //if (depth == 0) return bot.zobrist.test_hash(bot.board, bot.white_to_play, (bot.player_white.castle_rights << 2) | bot.player_black.castle_rights, bot.en_passant_square != -1 ? bot.en_passant_square % 8 : -1);

    uint64_t nodes = 0ULL;

    std::vector<Move> moves = bot.move_generator->generate_legal_moves();

    for (const Move& move : moves) {
        bot.make_move(move, true);
        nodes += perft(bot, depth - 1);
        bot.unmake_move(move);
    }

    return nodes;
}

// ROOT PERFT (prints move-wise counts)
void perft_root(Bot& bot, int depth, bool print_count) {
    display_board(bot.board);
    std::vector<Move> moves = bot.move_generator->generate_legal_moves();

    uint64_t total_nodes = 0;
    std::cout << "\nRunning for depth : " << depth << std::endl;
    for (const Move& move : moves) {
        bot.make_move(move, true);

        uint64_t nodes = perft(bot, depth - 1);
        total_nodes += nodes;

        bot.unmake_move(move);

        if (print_count) {
            std::cout << Util::get_simple_move_notation(move.start_square, move.target_square, move.move_type) << ": " << nodes << std::endl;
        }
    }

    std::cout << "\nTotal nodes : " << total_nodes << std::endl;
}

int main() {
    std::string mode;
    std::cout << "Enter mode (play/perft): ";
    std::cin >> mode;

    std::cin.ignore(); // clear buffer

    std::string fen;
    std::cout << "Enter FEN (or 'startpos'): ";
    std::getline(std::cin, fen);

    if (fen == "startpos") {
        fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    }

    if (mode == "perft") {
        int depth;
        std::cout << "Enter depth: ";
        std::cin >> depth;

        Bot bot(fen, depth);

        auto start = std::chrono::high_resolution_clock::now();

        perft_root(bot, depth, false);

        auto end = std::chrono::high_resolution_clock::now();

        double time = std::chrono::duration<double>(end - start).count();
        std::cout << "Time: " << time << " sec\n";
    }
    else if (mode == "play") {
        int search_time = 2000; // default search time
        Bot bot(fen, search_time);

        std::string command;

        while (true) {
            display_board(bot.board);

            std::cout << "\nEnter command:\n";
            std::cout << "1 -> Get bot move\n";
            std::cout << "2 -> Play move (e.g. a2a4)\n";
            std::cout << "3 -> Show legal moves\n";
            std::cout << "Type 'exit' to quit\n";
            std::cout << "> ";

            std::cin >> command;

            if (command == "exit") {
                break;
            }
            else if (command == "1") {
                Move best = bot.get_best_move();
                bot.make_move(best, false);

                std::string notation = best.start_square != -1 ? Util::get_simple_move_notation(best.start_square, best.target_square, best.move_type) : best.target_square == 0 ? "over" : "draw";
                std::cout << "Bot's move: " << notation << "(" << best.start_square << ", " << best.target_square << ")" << std::endl;
                if (notation == "over" || notation == "draw") break;
            }
            else if (command == "2") {
                std::string move_input;
                std::cout << "Enter move: ";
                std::cin >> move_input;

                if (move_input == "exit") break;
                else if (move_input.length() < 4) {
                    std::cout << "Invalid move entered!" << std::endl;
                    continue;
                }

                // Convert string to Move
                Move move_to_play = Util::get_move_from_simple_notation(move_input);
                if (move_to_play.move_type == Move::MoveType::INVALID) {
                    std::cout << "Invalid move entered!" << std::endl;
                    continue;
                }

                bool is_move_legal = false;
                bool is_promotion_move = Move::is_promotion_move(move_to_play.move_type);
                std::vector<Move> moves = bot.move_generator->generate_legal_moves();
                for (const Move& move : moves) {
                    if (move_to_play.start_square == move.start_square && move_to_play.target_square == move.target_square) {
                        if (is_promotion_move && Move::is_promotion_move(move.move_type)) {
                            is_move_legal = true;
                        }
                        else if (!is_promotion_move) {
                            move_to_play.move_type = move.move_type;
                            is_move_legal = true;
                        }
                        else {
                            is_move_legal = false;
                        }
                        break;
                    }
                }

                if (!is_move_legal) {
                    std::cout << "Illegal move entered!" << std::endl;
                    continue;
                }

                bot.make_move(move_to_play, false);
            }
            else if (command == "3") {
                std::vector<Move> moves = bot.move_generator->generate_legal_moves();
                std::cout << "Legal moves are: " << std::endl;
                for (const Move& move : moves) {
                    std::cout << Util::get_simple_move_notation(move.start_square, move.target_square, move.move_type) << std::endl;
                }
            }
            else {
                std::cout << "Invalid command\n";
            }
        }
    }
    else {
        std::cout << "Invalid mode selected.\n";
    }

    return 0;
}