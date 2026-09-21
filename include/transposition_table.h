#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <atomic>
#include <cstdint>

#include "moves.h"
#include "types.h"

enum class HashFlag : uint8_t {
    EXACT,
    ALPHA, // UPPER BOUND (fail-low) <= score
    BETA // LOWER BOUND (fail-high) >= score
};

// Plain snapshot of a TT slot, filled by probe(). Safe to use on the calling
// thread; it is a copy, not a pointer into the shared table.
struct TTEntry {
    U64 key = 0;
    int score = 0;
    int depth = 0;
    uint8_t age = 0;
    HashFlag flag = HashFlag::EXACT;
    moves::Move best_move = 0;
};

class TranspositionTable {
    // Lockless slot layout: payload words are written first, the key is
    // written last (release) and read first (acquire). A checksum over
    // key+payload lets readers detect torn reads from concurrent stores and
    // treat them as misses instead of trusting corrupt data.
    struct RawEntry {
        std::atomic<U64> key{0};
        std::atomic<U64> data{0};   // move(32) | depth(16) | flag(8) | age(8)
        std::atomic<uint32_t> score{0};
        std::atomic<U64> check{0};  // key ^ data ^ score ^ SALT
    };
    static constexpr U64 SALT = 0x9e3779b97f4a7a5ULL;

    RawEntry* table = nullptr;
    size_t size = 0;

    static U64 pack_data(int depth, HashFlag flag, moves::Move best_move, uint8_t age);
    static void unpack_data(U64 data, int& depth, HashFlag& flag, moves::Move& best_move, uint8_t& age);
public:
    explicit TranspositionTable(size_t mb_size);
    ~TranspositionTable();

    TranspositionTable(const TranspositionTable&) = delete;
    TranspositionTable& operator=(const TranspositionTable&) = delete;

    // Empties the table: call only when no search is running; UCI enforces
    // this via stop_and_join(). Concurrent probe/store during clear are
    // checksum-safe but may observe cleared slots.
    void clear() const;
    void store(U64 key, int depth, int score, HashFlag flag, moves::Move best_move, uint8_t age) const;
    // Frees and reallocates storage: call only when no search is running;
    // UCI enforces this via stop_and_join().
    void resize(size_t mb_size);

    // Returns true and fills `out` on a validated hit, false on miss or when
    // a concurrent store tore the slot mid-read.
    [[nodiscard]] bool probe(U64 key, TTEntry& out) const;
};

namespace tt {
    extern TranspositionTable table;
}

#endif // TRANSPOSITION_TABLE_H
