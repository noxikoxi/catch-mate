#include "transposition_table.h"
#include "config.h"

namespace tt {
    TranspositionTable table(config::transposition_table_size);
}

TranspositionTable::TranspositionTable(const size_t mb_size) {
    size = (mb_size * 1024 * 1024) / sizeof(TTEntry);
    table = new TTEntry[size];
}

TranspositionTable::~TranspositionTable() {
    delete[] table;
}

void TranspositionTable::clear() const {
    for (size_t i = 0; i < size; i++) table[i] = TTEntry{0, 0, 0, 0, HashFlag::EXACT, 0};
}

void TranspositionTable::store(const U64 key, const int depth, const int score, const HashFlag flag, const moves::Move best_move, const uint8_t age) const {
    TTEntry& entry = table[key % size];

    if (entry.key == 0 || entry.age != age || depth >= entry.depth) {
        entry.key = key;
        entry.score = static_cast<int16_t>(score);
        entry.depth = static_cast<uint16_t>(depth);
        entry.age = age;
        entry.flag = flag;
        entry.best_move = best_move;
    }
}

void TranspositionTable::resize(const size_t mb_size) {
    delete[] table;
    size = (mb_size * 1024 * 1024) / sizeof(TTEntry);
    table = new TTEntry[size];
    clear();
}

TTEntry* TranspositionTable::get(const U64 key) const {
    TTEntry& entry = table[key % size];
    if (entry.key == key) return &entry;
    return nullptr;
}
