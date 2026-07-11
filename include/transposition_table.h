#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include "moves.h"
#include "types.h"

enum class HashFlag : uint8_t {
    EXACT,
    ALPHA, // UPPER BOUND (fail-low) <= score
    BETA // LOWER BOUND (fail-high) >= score
};

struct TTEntry {
    U64 key;
    int16_t score;
    uint16_t depth;
    uint8_t age;
    HashFlag flag;
    moves::Move best_move;
};

class TranspositionTable {
    TTEntry* table;
    size_t size;
public:
    explicit TranspositionTable(size_t mb_size);
    ~TranspositionTable();

    void clear() const;
    void store(U64 key, int depth, int score, HashFlag flag, moves::Move best_move, uint8_t age) const;
    void resize(size_t mb_size);

    [[nodiscard]] TTEntry* get(U64 key) const;
};

namespace tt {
    extern TranspositionTable table;
}

#endif // TRANSPOSITION_TABLE_H