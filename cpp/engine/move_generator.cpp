#include "move_generator.h"
#include "bot.h"
#include "move_util.h"
#include "util.h"
#include "piece.h"
#include "player.h"
#include "move.h"
#include "vec2i.h"

MoveGenerator::MoveGenerator(Bot* bot)
    : _bot(bot) {
    if (!MoveUtil::is_initialized) {
        MoveUtil::initialize();
    }
}

std::vector<Move> MoveGenerator::generate_legal_moves() {
    return generate_legal_moves(false);
}

std::vector<Move> MoveGenerator::generate_legal_moves(bool captures_only) {
    player = _bot->white_to_play ? &_bot->player_white : &_bot->player_black;
    opponent = _bot->white_to_play ? &_bot->player_black : &_bot->player_white;

    attack_mask = 0ULL;
    check_mask = 0ULL;
    pin_mask = 0ULL;
    is_checked = false;
    is_double_checked = false;

    std::vector<Move> legal_moves;

    generate_attack_mask();

    // KING MOVES
    for (int target : MoveUtil::moves[player->king_index][MoveUtil::KING_INDEX]) {
        if (!Util::is_own_piece(player->color, _bot->board[target]) &&
            !is_square_attacked(target) &&
            (!captures_only || _bot->board[target] != 0)) {
            legal_moves.emplace_back(player->king_index, target, Move::MoveType::DEFAULT);
        }
    }

    if (is_double_checked)
        return legal_moves;

    if (!is_checked && !captures_only) {
        if (player->can_castle_king_side() &&
            _bot->board[player->king_index + 1] == 0 &&
            !is_square_attacked(player->king_index + 1) &&
            _bot->board[player->king_index + 2] == 0 &&
            !is_square_attacked(player->king_index + 2)) {

            legal_moves.emplace_back(player->king_index, player->king_index + 2, Move::MoveType::CASTLE_KING_SIDE);
        }

        if (player->can_castle_queen_side() &&
            _bot->board[player->king_index - 1] == 0 &&
            !is_square_attacked(player->king_index - 1) &&
            _bot->board[player->king_index - 2] == 0 &&
            !is_square_attacked(player->king_index - 2) &&
            _bot->board[player->king_index - 3] == 0) {

            legal_moves.emplace_back(player->king_index, player->king_index - 2, Move::MoveType::CASTLE_QUEEN_SIDE);
        }
    }

    int square;

    // PAWNS
    for (int i = 0; i < player->pawns.current_count; i++) {
        square = player->pawns.piece_position[i];

        int row = square / 8;
        int col = square % 8;
        int row_delta = _bot->white_to_play ? 1 : -1;

        int target = Util::get_square(row + row_delta, col);

        if (_bot->board[target] == 0 &&
            (!is_square_pinned(square) ||
                is_moving_along_pin(player->king_index, square, target)) &&
            (!is_checked || is_blocking_check(target))) {

            if ((_bot->white_to_play && row == 6) ||
                (!_bot->white_to_play && row == 1)) {

                legal_moves.emplace_back(square, target, Move::MoveType::PROMOTE_QUEEN);
                legal_moves.emplace_back(square, target, Move::MoveType::PROMOTE_ROOK);
                legal_moves.emplace_back(square, target, Move::MoveType::PROMOTE_BISHOP);
                legal_moves.emplace_back(square, target, Move::MoveType::PROMOTE_KNIGHT);
            }
            else if (!captures_only) {
                legal_moves.emplace_back(square, target, Move::MoveType::DEFAULT);
            }
        }

        int target2 = Util::get_square(row + row_delta * 2, col);

        if (!captures_only && 
            ((_bot->white_to_play && row == 1) || (!_bot->white_to_play && row == 6)) &&
            _bot->board[target] == 0 && _bot->board[target2] == 0 &&
            (!is_square_pinned(square) || is_moving_along_pin(player->king_index, square, target2)) &&
            (!is_checked || is_blocking_check(target2))) {

            legal_moves.emplace_back(square, target2, Move::MoveType::TWO_SQUARES);
        }

        for (int col_delta = -1; col_delta <= 1; col_delta++) {
            if (col_delta == 0 || col + col_delta < 0 || col + col_delta > 7)
                continue;

            int capture_target = Util::get_square(row + row_delta, col + col_delta);

            if ((!is_square_pinned(square) || is_moving_along_pin(player->king_index, square, capture_target)) && 
                ((Util::is_opponent_piece(player->color, _bot->board[capture_target]) && (!is_checked || is_blocking_check(capture_target))) ||
                 (capture_target == _bot->en_passant_square && can_capture_en_passant(square)))) {

                if (capture_target == _bot->en_passant_square) {
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::EN_PASSANT);
                }
                else if ((_bot->white_to_play && row == 6) ||
                    (!_bot->white_to_play && row == 1)) {
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::PROMOTE_QUEEN);
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::PROMOTE_ROOK);
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::PROMOTE_BISHOP);
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::PROMOTE_KNIGHT);
                }
                else {
                    legal_moves.emplace_back(square, capture_target, Move::MoveType::DEFAULT);
                }
            }
        }
    }

    // KNIGHTS
    for (int i = 0; i < player->knights.current_count; i++) {
        square = player->knights.piece_position[i];
        if (is_square_pinned(square))
            continue;

        for (int target : MoveUtil::moves[square][MoveUtil::KNIGHT_INDEX]) {
            if (!Util::is_own_piece(player->color, _bot->board[target]) &&
                (!is_checked || is_blocking_check(target)) &&
                (!captures_only || _bot->board[target] != 0)) {
                legal_moves.emplace_back(square, target, Move::MoveType::DEFAULT);
            }
        }
    }

    // QUEENS, ROOKS, BISHOPS
    get_sliding_moves(player->queens, MoveUtil::DIR_LEFT, MoveUtil::DIR_RIGHT_DOWN, legal_moves, captures_only);
    get_sliding_moves(player->rooks, MoveUtil::DIR_LEFT, MoveUtil::DIR_DOWN, legal_moves, captures_only);
    get_sliding_moves(player->bishops, MoveUtil::DIR_LEFT_UP, MoveUtil::DIR_RIGHT_DOWN, legal_moves, captures_only);

    return legal_moves;
}

void MoveGenerator::get_sliding_moves(const Piece& piece, int dir_start, int dir_end, std::vector<Move>& legal_moves, bool captures_only) {
    for (int index = 0; index < piece.current_count; index++) {
        int square = piece.piece_position[index];
        bool is_pinned = is_square_pinned(square);

        for (int dir = dir_start; dir <= dir_end; dir++) {
            bool check_pin = true;
            const auto& ray = MoveUtil::sliding_moves[square][dir];
            for (int target_square : ray) {
                if (check_pin && is_pinned && !is_moving_along_pin(player->king_index, square, target_square)) {
                    break;
                }
                else {
                    check_pin = false; // check only once
                }

                if ((!is_checked || is_blocking_check(target_square)) &&
                    !Util::is_own_piece(player->color, _bot->board[target_square]) &&
                    (!captures_only || _bot->board[target_square] != 0)) {

                    legal_moves.emplace_back(square, target_square, Move::MoveType::DEFAULT);
                }
                if (_bot->board[target_square] != 0) {
                    break; // blocked
                }
            }
        }
    }
}

// TODO: fix this
bool MoveGenerator::can_capture_en_passant(int square) {
    int ep_piece_square = _bot->en_passant_square - (_bot->white_to_play ? 8 : -8);
    if (is_checked) {
        // Only one check is possible at this point, if the EP pawn is giving the check, capture is possible
        return is_blocking_check(ep_piece_square);
    }
    int row = square / 8;
    int col = square % 8;
    int ep_col = _bot->en_passant_square % 8;

    int king_row = player->king_index / 8;
    int king_col = player->king_index % 8;

    // If king is not on same rank, no horizontal pin possible
    if (king_row != row) {
        return true;
    }

    int left_col = col < ep_col ? col - 1 : col - 2;
    int right_col = col < ep_col ? col + 2 : col + 1;

    int col_delta = king_col > col ? right_col : left_col;
    int delta = king_col > col ? 1 : -1;
    while (col_delta != king_col) {
        if (_bot->board[Util::get_square(row, col_delta)] != 0) {
            // Check the space between the ep pawns and the king for any piece, it is gauranteed it cannot be check.
            // So if any piece is found it is either not checking the king or it is a sliding piece and it is blocked.
            return true;
        }
        col_delta += delta;
    }

    // If no piece is found between the ep pawns and the king it is possible that there is a 
    // sliding piece on the opposite side which is pinning the pawns
    col_delta = king_col > col ? left_col : right_col;
    delta = king_col > col ? -1 : 1;
    while (col_delta >= 0 && col_delta < 8) {
        int piece = _bot->board[Util::get_square(row, col_delta)];
        if (piece != 0) {
            // If own piece is found or enemy piece is found which is not rook or queen, then there is no pin and can capture
            return Util::is_own_piece(player->color, piece) || !Piece::is_rook_or_queen(piece);
        }
        col_delta += delta;
    }
    return true; // There is no piece on the opposite side
}

bool MoveGenerator::is_square_attacked(int square) {
    return (attack_mask & Util::SQUARE_MASKS[square]) != 0;
}

bool MoveGenerator::is_square_pinned(int square) {
    return (pin_mask & Util::SQUARE_MASKS[square]) != 0;
}

bool MoveGenerator::is_blocking_check(int square) {
    return (check_mask & Util::SQUARE_MASKS[square]) != 0;
}

int MoveGenerator::sign(int x) {
    return (x > 0) - (x < 0);
}

bool MoveGenerator::is_moving_along_pin(int king_index, int start, int target) {
    Vec2i dir_king_to_piece = get_direction(king_index, start);
    Vec2i dir_piece_to_target = get_direction(start, target);

    // Must be same direction OR exact opposite
    return dir_king_to_piece == dir_piece_to_target ||
        dir_king_to_piece == -dir_piece_to_target;
}

Vec2i MoveGenerator::get_direction(int from, int to) {
    Vec2i a = to_row_col(from);
    Vec2i b = to_row_col(to);

    int dr = b.x - a.x;
    int dc = b.y - a.y;

    return Vec2i(sign(dr), sign(dc));
}

Vec2i MoveGenerator::to_row_col(int index) {
    return Vec2i(index / 8, index % 8);
}

void MoveGenerator::generate_attack_mask() {
    // KING attack mask
    int square = opponent->king_index;
    int row;
    int col;

    for (int target_square : MoveUtil::moves[square][MoveUtil::KING_INDEX]) {
        attack_mask |= Util::SQUARE_MASKS[target_square];
    }

    // KNIGHT attack mask
    for (int index = 0; index < opponent->knights.current_count; index++) {
        square = opponent->knights.piece_position[index];

        for (int target_square : MoveUtil::moves[square][MoveUtil::KNIGHT_INDEX]) {
            attack_mask |= Util::SQUARE_MASKS[target_square];

            if (target_square == player->king_index) {
                if (is_checked) {
                    is_double_checked = true;
                }
                else {
                    is_checked = true;
                }

                check_mask |= Util::SQUARE_MASKS[target_square] | Util::SQUARE_MASKS[square];
            }
        }
    }

    // PAWN attack mask
    for (int index = 0; index < opponent->pawns.current_count; index++) {
        square = opponent->pawns.piece_position[index];
        row = square / 8;
        col = square % 8;

        int row_delta = _bot->white_to_play ? -1 : 1;

        for (int col_delta = -1; col_delta <= 1; col_delta++) {
            if (col_delta != 0 && col + col_delta >= 0 && col + col_delta < 8) {

                int target_square = Util::get_square(row + row_delta, col + col_delta);
                attack_mask |= Util::SQUARE_MASKS[target_square];

                if (target_square == player->king_index) {
                    if (is_checked) {
                        is_double_checked = true;
                    }
                    else {
                        is_checked = true;
                    }

                    check_mask |= Util::SQUARE_MASKS[target_square] | Util::SQUARE_MASKS[square];
                }
            }
        }
    }

    // QUEEN, ROOK, BISHOP attack masks
    add_sliding_piece_attack_mask(opponent->queens, MoveUtil::DIR_LEFT, MoveUtil::DIR_RIGHT_DOWN);
    add_sliding_piece_attack_mask(opponent->rooks, MoveUtil::DIR_LEFT, MoveUtil::DIR_DOWN);
    add_sliding_piece_attack_mask(opponent->bishops, MoveUtil::DIR_LEFT_UP, MoveUtil::DIR_RIGHT_DOWN);
}

void MoveGenerator::add_sliding_piece_attack_mask(Piece& piece, int dir_start, int dir_end) {
    for (int index = 0; index < piece.current_count; index++) {
        int square = piece.piece_position[index];
        for (int dir = dir_start; dir <= dir_end; dir++) {
            uint64_t current_check_mask = 0ULL;
            uint64_t current_pin_mask = 0ULL;
            bool player_piece_found = false;
            bool king_found = false;

            const auto& ray = MoveUtil::sliding_moves[square][dir];
            for (int target_square : ray) {
                if (player_piece_found) {
                    current_pin_mask |= Util::SQUARE_MASKS[target_square];
                }
                else {
                    attack_mask |= Util::SQUARE_MASKS[target_square];
                    if (!king_found) {
                        current_check_mask |= Util::SQUARE_MASKS[target_square];
                    }
                }

                if (king_found) {
                    break;
                }
                if (_bot->board[target_square] != 0) {
                    if (Util::is_own_piece(opponent->color, _bot->board[target_square])) {
                        break;
                    }
                    else if (target_square == player->king_index) {
                        king_found = true;

                        if (player_piece_found) {
                            pin_mask |= current_pin_mask; // pin found
                            break;
                        }

                        if (is_checked) {
                            is_double_checked = true;
                        }
                        else {
                            is_checked = true;
                        }

                        // include attacker square so capture resolves check
                        current_check_mask |= Util::SQUARE_MASKS[square];
                    }
                    else {
                        if (player_piece_found) {
                            // second blocking piece, no pin
                            break;
                        }
                        else {
                            current_pin_mask = Util::SQUARE_MASKS[target_square];
                            player_piece_found = true;
                        }
                    }
                } 
            }

            if (king_found && !player_piece_found) {
                // squares that can block the check
                check_mask |= current_check_mask;
            }
        }
    }
}