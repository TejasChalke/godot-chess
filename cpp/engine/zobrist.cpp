#include "zobrist.h"
#include "piece.h"

#include <iostream>
#include <random>
#include <cstdint>

namespace {
    constexpr uint64_t ZOBRIST_SEED = 0x290620012026ULL;

    constexpr int SIDE_OFFSET = 12 * 64;
    constexpr int CASTLING_OFFSET = SIDE_OFFSET + 1;
    constexpr int EN_PASSANT_OFFSET = CASTLING_OFFSET + 16;
}

Zobrist::Zobrist()
    : hash(0) {
    std::mt19937_64 rng(ZOBRIST_SEED);

    for (uint64_t& number : numbers) {
        number = rng();
    }
}

void Zobrist::update_piece_hash(int index, int piece_mask) {
    if (piece_mask <= 0) return;

    int piece_index = get_piece_index(piece_mask);
    hash ^= numbers[piece_index * 64 + index];
}

void Zobrist::update_side_to_move_hash() {
    hash ^= numbers[SIDE_OFFSET];
}

void Zobrist::update_castling_hash(int initial_castle_mask) {
    hash ^= numbers[CASTLING_OFFSET + initial_castle_mask];
}

void Zobrist::update_castling_hash(int prev_castle_mask, int new_castle_mask) {
    hash ^= numbers[CASTLING_OFFSET + prev_castle_mask];
    hash ^= numbers[CASTLING_OFFSET + new_castle_mask];
}

void Zobrist::update_ep_hash(int prev_file, int new_file) {
    if (prev_file >= 0) {
        hash ^= numbers[EN_PASSANT_OFFSET + prev_file];
    }

    if (new_file >= 0) {
        hash ^= numbers[EN_PASSANT_OFFSET + new_file];
    }
}

int Zobrist::get_piece_index(int piece_mask) {
    int piece_color_offset = (piece_mask & Piece::COLOR_MASK) == 8 ? 0 : 6; // White starts from 0, black starts from 6
    int piece_type_offset = (piece_mask & Piece::PIECE_MASK) - 1; // Piece type would be 0 - 5

    return piece_color_offset + piece_type_offset;
}

// Returns 1 if the hashes don't match
int Zobrist::test_hash(int board[], bool white_to_move, int current_castle_mask, int ep_file) {
    uint64_t current_hash = 0;
    current_hash ^= !white_to_move ? numbers[SIDE_OFFSET] : 0;
    current_hash ^= numbers[CASTLING_OFFSET + current_castle_mask];
    current_hash ^= ep_file >= 0 ? numbers[EN_PASSANT_OFFSET + ep_file] : 0;

    for (int index = 0; index < 64; index++) {
        int piece_mask = board[index];
        if (piece_mask <= 0) continue;

        int piece_index = get_piece_index(piece_mask);
        current_hash ^= numbers[piece_index * 64 + index];
    }
    if (hash != current_hash) {
        std::cout << "Correct hash : " << current_hash << ", Incorrect hash : " << hash << std::endl;
    }
    return hash == current_hash ? 0 : 1;
}