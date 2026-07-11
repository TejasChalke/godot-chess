#include "bot.h"
#include "util.h"
#include "piece.h"
#include "move_data.h"
#include "move_util.h"
#include "evaluator.h"
#include "zobrist.h"
#include "transposition_table.h"

#include <sstream>
#include <cctype>
#include <iostream>
#include <algorithm>
#include <chrono>

Bot::Bot() 
    : player_white("White", Piece::COLOR_WHITE),
    player_black("Black", Piece::COLOR_BLACK) {
    Bot("", -1);
}

Bot::Bot(const std::string& fen_input, int search_time_in_millis)
    : player_white("White", Piece::COLOR_WHITE),
    player_black("Black", Piece::COLOR_BLACK),
    white_to_play(true),
    en_passant_square(-1),
    half_move_clock(0),
    full_move_counter(0) {

    if (!Util::is_initialized) {
        Util::initialize();
    }

    std::string fen = fen_input;

    if (fen.empty()) {
        fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    }
    if (search_time_in_millis == -1) search_time_in_millis = 2000; // default search for 2 secs

    for (int i = 0; i < 64; i++) {
        board[i] = 0;
    }

    std::stringstream ss(fen);
    std::vector<std::string> parts;
    std::string part;

    while (ss >> part) {
        parts.push_back(part);
    }

    // --- BOARD PARSING ---
    int row = 7;
    int col = 0;
    zobrist = Zobrist();

    for (char p : parts[0]) {
        if (p == '/') {
            row--;
            col = 0;
            continue;
        }

        if (isdigit(p)) {
            col += p - '0';
            continue;
        }

        int square = row * 8 + col;
        int piece_type = -1;
        int piece_color = -1;

        if (p == 'K') {
            player_white.king_index = square;
            piece_type = Piece::TYPE_KING;
            piece_color = Piece::COLOR_WHITE;
        }
        else if (std::string("RNBQP").find(p) != std::string::npos) {
            piece_type = player_white.add_piece_from_char(p, square);
            piece_color = Piece::COLOR_WHITE;
        }
        else if (p == 'k') {
            player_black.king_index = square;
            piece_type = Piece::TYPE_KING;
            piece_color = Piece::COLOR_BLACK;
        }
        else if (std::string("rnbqp").find(p) != std::string::npos) {
            piece_type = player_black.add_piece_from_char(p, square);
            piece_color = Piece::COLOR_BLACK;
        }

        if (piece_color != -1) {
            board[square] = piece_color | piece_type;
            zobrist.update_piece_hash(square, board[square]);
        }

        col++;
    }

    // --- SIDE TO MOVE ---
    white_to_play = (parts.size() <= 1 || parts[1] == "w");
    if (!white_to_play) zobrist.update_side_to_move_hash();

    // --- CASTLING ---
    if (parts.size() > 2) {
        std::string castle = parts[2];

        if (castle.find('K') != std::string::npos)
            player_white.castle_rights |= Player::KING_SIDE_CASTLE_MASK;

        if (castle.find('Q') != std::string::npos)
            player_white.castle_rights |= Player::QUEEN_SIDE_CASTLE_MASK;

        if (castle.find('k') != std::string::npos)
            player_black.castle_rights |= Player::KING_SIDE_CASTLE_MASK;

        if (castle.find('q') != std::string::npos)
            player_black.castle_rights |= Player::QUEEN_SIDE_CASTLE_MASK;
        zobrist.update_castling_hash((player_white.castle_rights << 2) | player_black.castle_rights);
    }

    // --- EN PASSANT ---
    if (parts.size() > 3 && parts[3] != "-") {
        en_passant_square = Util::get_square_from_notation(parts[3]);
        zobrist.update_ep_hash(-1, en_passant_square % 8);
    }

    // --- CLOCKS ---
    if (parts.size() > 4)
        half_move_clock = std::stoi(parts[4]);

    if (parts.size() > 5)
        full_move_counter = std::stoi(parts[5]);

    move_generator = new MoveGenerator(this);
    evaluator = new Evaluator(this);
    search_time = std::chrono::milliseconds(search_time_in_millis);
    tt = TranspositionTable(32);
}

Bot::~Bot() {
    delete move_generator;
    delete evaluator;
}

// --- SEARCH (PERFT STYLE) ---

Move Bot::get_best_move() {
    int eval;
    best_move = Move();
    start_time = std::chrono::steady_clock::now();
    search_terminated = false;

    for (int depth = 1; depth < 64; depth++) {
        max_depth_this_iteration = depth;
        best_move_this_iteration = Move();
        int current_eval = find_best_move(0, MIN_VALUE, MAX_VALUE);

        if (best_move_this_iteration.start_square != -2) {
            best_move = best_move_this_iteration;
            eval = current_eval;
        }

        if (search_terminated) {
            max_depth_this_iteration--;
            break;
        }
    }

    std::cout << "\nFound best move: " << Util::get_simple_move_notation(best_move.start_square, best_move.target_square, best_move.move_type)
        << " with eval: " << eval << " for depth: " << max_depth_this_iteration << std::endl;
    return best_move;
}

int Bot::find_best_move(int current_depth, int alpha, int beta) {
    if (current_depth == max_depth_this_iteration) {
        return quiescence_search(alpha, beta);
    }
    // Search time has elapsed
    if (std::chrono::steady_clock::now() - start_time >= search_time) {
        search_terminated = true;
        return beta;
    }

    int original_alpha = alpha;
    int remaining_depth = max_depth_this_iteration - current_depth;

    auto* entry = tt.probe(zobrist.hash);

    if (entry && entry->depth >= remaining_depth) {
        switch (entry->flag) {
        case TranspositionTable::EXACT:
            if (current_depth == 0) {
                best_move_this_iteration = entry->best_move;
            }
            return entry->score;

        case TranspositionTable::LOWER_BOUND:
            alpha = std::max(alpha, entry->score);
            break;

        case TranspositionTable::UPPER_BOUND:
            beta = std::min(beta, entry->score);
            break;
        }

        if (alpha >= beta) {
            if (current_depth == 0) {
                best_move_this_iteration = entry->best_move;
            }
            return entry->score;
        }
    }

    std::vector<Move> legal_moves = move_generator->generate_legal_moves();
    if (legal_moves.empty()) {
        if (current_depth == 0) {
            best_move = Move(-1, move_generator->is_checked ? 0 : -1, Move::MoveType::INVALID);
        }
        return move_generator->is_checked ? MIN_EVAL + current_depth : 0;
    }

    const std::vector<ScoredMove> scoredMoves = sort_moves(legal_moves, current_depth == 0 ? best_move : Bot::INVALID_MOVE, entry ? entry->best_move : Bot::INVALID_MOVE);
    Move best_move_at_node = Bot::INVALID_MOVE;
    for (const ScoredMove& s_move : scoredMoves) {
        make_move(s_move.move, true);
        int eval = -find_best_move(current_depth + 1, -beta, -alpha);
        unmake_move(s_move.move);

        // Search time has elapsed
        if (std::chrono::steady_clock::now() - start_time >= search_time) {
            search_terminated = true;
            return beta;
        }

        if (eval > alpha) {
            alpha = eval;
            best_move_at_node = s_move.move;

            if (current_depth == 0) {
                best_move_this_iteration = s_move.move;
            }
        }

        if (alpha >= beta) {
            break;
        }
    }

    if (!search_terminated) {
        TranspositionTable::Flag flag;

        if (alpha <= original_alpha)
            flag = TranspositionTable::UPPER_BOUND;
        else if (alpha >= beta)
            flag = TranspositionTable::LOWER_BOUND;
        else
            flag = TranspositionTable::EXACT;

        tt.store(
            zobrist.hash,
            remaining_depth,
            alpha,
            flag,
            best_move_at_node
        );
    }
    return alpha;
}

int Bot::quiescence_search(int alpha, int beta) {
    int stand_pat = evaluator->evaluate();

    // Beta cutoff
    if (stand_pat >= beta) return beta;

    // Improve alpha
    if (stand_pat > alpha) alpha = stand_pat;

    // Search time has elapsed
    if (std::chrono::steady_clock::now() - start_time >= search_time) {
        search_terminated = true;
        return beta; // did not look at all captures, possible we missed something
    }

    std::vector<Move> legal_moves = move_generator->generate_legal_moves(true);

    const std::vector<ScoredMove> scoredMoves = sort_moves(legal_moves, Bot::INVALID_MOVE, Bot::INVALID_MOVE);
    for (const ScoredMove& s_move : scoredMoves) {
        make_move(s_move.move, true);
        int eval = -quiescence_search(-beta, -alpha);
        unmake_move(s_move.move);

        if (eval >= beta) return beta;

        if (eval > alpha) alpha = eval;

        // Search time has elapsed
        if (std::chrono::steady_clock::now() - start_time >= search_time) {
            search_terminated = true;
            return beta; // did not look at all captures, possible we missed something
        }
    }
    return alpha;
}

void Bot::make_move(const Move& move, bool add_to_stack) {
    int captured_piece = 0;
    int new_ep_square = -1;

    Player* player = white_to_play ? &player_white : &player_black;
    Player* opponent = white_to_play ? &player_black : &player_white;

    int current_piece = board[move.start_square];
    zobrist.update_piece_hash(move.start_square, current_piece);

    int white_castle_mask = player_white.castle_rights;
    int black_castle_mask = player_black.castle_rights;

    // --- CASTLING RIGHTS UPDATE (moving side) ---
    if (player->can_castle() && player->king_index == move.start_square) {
        player->remove_castle_right(Player::CASTLE_MASK);
    }
    else if (player->can_castle_king_side() &&
        ((white_to_play && move.start_square == MoveUtil::WHITE_KSC_ROOK) ||
            (!white_to_play && move.start_square == MoveUtil::BLACK_KSC_ROOK))) {

        player->remove_castle_right(Player::KING_SIDE_CASTLE_MASK);
    }
    else if (player->can_castle_queen_side() &&
        ((white_to_play && move.start_square == MoveUtil::WHITE_QSC_ROOK) ||
            (!white_to_play && move.start_square == MoveUtil::BLACK_QSC_ROOK))) {

        player->remove_castle_right(Player::QUEEN_SIDE_CASTLE_MASK);
    }

    // --- CAPTURE ---
    if (Util::is_opponent_piece(player->color, board[move.target_square])) {
        captured_piece = board[move.target_square];
        opponent->remove_piece(captured_piece, move.target_square);

        // update opponent castling rights if rook captured
        if (opponent->can_castle_king_side() &&
            ((white_to_play && move.target_square == MoveUtil::BLACK_KSC_ROOK) ||
                (!white_to_play && move.target_square == MoveUtil::WHITE_KSC_ROOK))) {

            opponent->remove_castle_right(Player::KING_SIDE_CASTLE_MASK);
        }
        else if (opponent->can_castle_queen_side() &&
            ((white_to_play && move.target_square == MoveUtil::BLACK_QSC_ROOK) ||
                (!white_to_play && move.target_square == MoveUtil::WHITE_QSC_ROOK))) {

            opponent->remove_castle_right(Player::QUEEN_SIDE_CASTLE_MASK);
        }
    }

    // --- SPECIAL MOVES ---
    if (move.move_type == Move::MoveType::CASTLE_KING_SIDE) {
        int rook_square = white_to_play ? MoveUtil::WHITE_KSC_ROOK : MoveUtil::BLACK_KSC_ROOK;

        zobrist.update_piece_hash(rook_square, board[rook_square]);
        player->update_piece(board[rook_square], rook_square, move.target_square - 1);

        board[move.target_square - 1] = board[rook_square];
        board[rook_square] = 0;
        zobrist.update_piece_hash(move.target_square - 1, board[move.target_square - 1]);
    }
    else if (move.move_type == Move::MoveType::CASTLE_QUEEN_SIDE) {
        int rook_square = white_to_play ? MoveUtil::WHITE_QSC_ROOK : MoveUtil::BLACK_QSC_ROOK;

        zobrist.update_piece_hash(rook_square, board[rook_square]);
        player->update_piece(board[rook_square], rook_square, move.target_square + 1);

        board[move.target_square + 1] = board[rook_square];
        board[rook_square] = 0;
        zobrist.update_piece_hash(move.target_square + 1, board[move.target_square + 1]);
    }
    else if (move.move_type == Move::MoveType::TWO_SQUARES) {
        new_ep_square = move.target_square - (white_to_play ? 8 : -8);
    }
    else if (move.move_type == Move::MoveType::EN_PASSANT) {
        captured_piece = Piece::TYPE_PAWN | opponent->color;

        int ep_square = move.target_square - (white_to_play ? 8 : -8);

        board[ep_square] = 0;
        opponent->remove_piece(captured_piece, ep_square);
        zobrist.update_piece_hash(ep_square, captured_piece);
    }
    else if (move.move_type != Move::MoveType::DEFAULT) {
        // PROMOTION
        player->remove_piece(board[move.start_square], move.start_square);

        current_piece = Piece::get_promotion_piece(move.move_type) | player->color;

        player->add_piece(current_piece, move.start_square);
    }

    // --- MOVE PIECE ---
    board[move.target_square] = current_piece;
    board[move.start_square] = 0;

    player->update_piece(current_piece, move.start_square, move.target_square);

    // update king index
    if (move.start_square == player->king_index) {
        player->king_index = move.target_square;
    }

    // --- SAVE STATE ---
    if (add_to_stack) {
        move_stack.emplace_back(
            white_castle_mask,
            black_castle_mask,
            captured_piece,
            en_passant_square
        );
    }
    zobrist.update_piece_hash(move.target_square, current_piece);
    if (move.move_type != Move::MoveType::EN_PASSANT)
        zobrist.update_piece_hash(move.target_square, captured_piece);
    zobrist.update_side_to_move_hash();
    zobrist.update_castling_hash((white_castle_mask << 2) | black_castle_mask, (player_white.castle_rights << 2) | player_black.castle_rights);
    zobrist.update_ep_hash(en_passant_square != -1 ? en_passant_square % 8 : -1, new_ep_square != -1 ? new_ep_square % 8 : -1);

    // --- UPDATE GAME STATE ---
    en_passant_square = new_ep_square;
    white_to_play = !white_to_play;
}

void Bot::unmake_move(const Move& move) {
    // restore turn first (same as GDScript)
    white_to_play = !white_to_play;

    Player* player = white_to_play ? &player_white : &player_black;
    Player* opponent = white_to_play ? &player_black : &player_white;

    MoveData move_data = move_stack.back();
    move_stack.pop_back();

    zobrist.update_piece_hash(move.target_square, board[move.target_square]);
    if (move.move_type != Move::MoveType::EN_PASSANT)
        zobrist.update_piece_hash(move.target_square, move_data.captured_piece);
    zobrist.update_side_to_move_hash();
    zobrist.update_castling_hash((player_white.castle_rights << 2) | player_black.castle_rights, (move_data.white_castle_mask << 2) | move_data.black_castle_mask);
    zobrist.update_ep_hash(en_passant_square != -1 ? en_passant_square % 8 : -1, move_data.ep_square != -1 ? move_data.ep_square % 8 : -1);

    // restore king position if needed
    if (move.target_square == player->king_index) {
        player->king_index = move.start_square;
    }

    // move piece back
    player->update_piece(board[move.target_square], move.target_square, move.start_square);

    // restore captured piece (normal capture case)
    if (move_data.captured_piece != 0) {
        opponent->add_piece(move_data.captured_piece, move.target_square);
    }

    board[move.start_square] = board[move.target_square];
    board[move.target_square] = move_data.captured_piece;

    // restore state
    en_passant_square = move_data.ep_square;
    player_white.castle_rights = move_data.white_castle_mask;
    player_black.castle_rights = move_data.black_castle_mask;

    // --- SPECIAL CASES ---
    if (move.move_type == Move::MoveType::CASTLE_KING_SIDE) {
        int rook_square = white_to_play ? MoveUtil::WHITE_KSC_ROOK : MoveUtil::BLACK_KSC_ROOK;

        zobrist.update_piece_hash(move.target_square - 1, board[move.target_square - 1]);
        player->update_piece(board[move.target_square - 1],
            move.target_square - 1,
            rook_square);

        board[rook_square] = Piece::TYPE_ROOK | player->color;
        board[move.target_square - 1] = 0;
        zobrist.update_piece_hash(rook_square, board[rook_square]);
    }
    else if (move.move_type == Move::MoveType::CASTLE_QUEEN_SIDE) {
        int rook_square = white_to_play ? MoveUtil::WHITE_QSC_ROOK : MoveUtil::BLACK_QSC_ROOK;

        zobrist.update_piece_hash(move.target_square + 1, board[move.target_square + 1]);
        player->update_piece(board[move.target_square + 1],
            move.target_square + 1,
            rook_square);

        board[rook_square] = Piece::TYPE_ROOK | player->color;
        board[move.target_square + 1] = 0;
        zobrist.update_piece_hash(rook_square, board[rook_square]);
    }
    else if (move.move_type == Move::MoveType::EN_PASSANT) {
        int ep_square = move.target_square - (white_to_play ? 8 : -8);

        opponent->update_piece(board[move.target_square],
            move.target_square,
            ep_square);

        board[ep_square] = board[move.target_square];
        board[move.target_square] = 0;
        zobrist.update_piece_hash(ep_square, board[ep_square]);
    }
    else if (Move::is_promotion_move(move.move_type)) {
        // remove promoted piece
        player->remove_piece(board[move.start_square], move.start_square);

        // restore pawn
        board[move.start_square] = Piece::TYPE_PAWN | player->color;

        player->add_piece(board[move.start_square], move.start_square);
    }
    zobrist.update_piece_hash(move.start_square, board[move.start_square]);
}

int Bot::score_move(const Move& move) {
    int score = 0;

    int attacker = board[move.start_square];
    int victim = board[move.target_square];

    // --- Captures (MVV-LVA) ---
    if (victim != 0) {
        int victim_value = Evaluator::get_piece_value(victim);
        int attacker_value = Evaluator::get_piece_value(attacker);

        score += 10000; // ensure captures always first
        score += victim_value * 10;
        score -= attacker_value;
    }
    else if (Move::MoveType::EN_PASSANT == move.move_type) {
        score += 10000 + Evaluator::PAWN_POINTS * 10 - Evaluator::get_piece_value(attacker);
    }

    // --- Promotions ---
    if (Move::is_promotion_move(move.move_type)) {
        score += 8000;
    }

    // --- Castling ---
    if (move.move_type == Move::MoveType::CASTLE_KING_SIDE || move.move_type == Move::MoveType::CASTLE_QUEEN_SIDE) {
        score += 1000;
    }

    return score;
}

std::vector<ScoredMove> Bot::sort_moves(std::vector<Move>& moves, Move best_move_previous_iteration, Move tt_hash_move) {
    std::vector<ScoredMove> scored;
    if (moves.empty()) return scored;

    int score = 0;
    scored.reserve(moves.size());
    for (const auto& m : moves) {
        if (best_move_previous_iteration.start_square == m.start_square && best_move_previous_iteration.target_square == m.target_square && best_move_previous_iteration.move_type == m.move_type) {
            score = Bot::MAX_EVAL - 1; // check previous best move on priority
        }
        else if (tt_hash_move.start_square == m.start_square && tt_hash_move.target_square == m.target_square && tt_hash_move.move_type == m.move_type) {
            score = Bot::MAX_EVAL; // if we have a hashed move check it first
        }
        else {
            score = score_move(m);
        }
        scored.push_back({ m, score });
    }

    std::sort(scored.begin(), scored.end(),
        [](const ScoredMove& a, const ScoredMove& b) {
            return a.score > b.score;
        }
    );
    return scored;
}