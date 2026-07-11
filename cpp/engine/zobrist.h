#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <cstdint>
#include <array>

class Zobrist {
private:
	static constexpr int NUM_HASHES = 12 * 64 + 1 + 16 + 8;
	std::array<uint64_t, NUM_HASHES> numbers;

public:
	uint64_t hash;

public:
	Zobrist();
	void update_piece_hash(int index, int piece_mask);
	void update_side_to_move_hash();
	void update_castling_hash(int initial_castle_mask);
	void update_castling_hash(int prev_castle_mask, int new_castle_mask);
	void update_ep_hash(int prev_file, int new_file);
	int test_hash(int board[], bool white_to_move, int current_castle_mask, int ep_file);

private:
	int get_piece_index(int piece_mask);
};

#endif