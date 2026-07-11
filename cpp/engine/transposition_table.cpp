#include "transposition_table.h"

TranspositionTable::TranspositionTable(size_t megabytes) {
    size = (megabytes * 1024 * 1024) / sizeof(Entry);
    table.resize(size);
}

void TranspositionTable::clear() {
    for (Entry& entry : table) {
        entry.valid = false;
        entry.depth = -1;
    }
}

TranspositionTable::Entry* TranspositionTable::probe(uint64_t key) {
    Entry& entry = table[key % size];

    if (entry.valid && entry.key == key)
        return &entry;

    return nullptr;
}

void TranspositionTable::store(
    uint64_t key,
    int depth,
    int score,
    Flag flag,
    const Move& best_move) {
    Entry& entry = table[key % size];

    // Depth preferred replacement
    if (!entry.valid || depth >= entry.depth)
    {
        entry.key = key;
        entry.depth = depth;
        entry.score = score;
        entry.flag = flag;
        entry.best_move = best_move;
        entry.valid = true;
    }
}