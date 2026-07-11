#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>

#include "move.h"

class TranspositionTable {
public:
    enum Flag : uint8_t {
        EXACT,
        LOWER_BOUND,
        UPPER_BOUND
    };

    struct Entry {
        uint64_t key = 0;

        int score = 0;
        int depth = -1;

        Move best_move;
        Flag flag = EXACT;

        bool valid = false;
    };

private:
    std::vector<Entry> table;
    size_t size;

public:
    explicit TranspositionTable(size_t megabytes = 32);

    void clear();

    void store(
        uint64_t key,
        int depth,
        int score,
        Flag flag,
        const Move& best_move
    );

    Entry* probe(uint64_t key);
};

#endif