#include <cassert>

#include "transposition_table.h"
#include "config.h"

namespace tt {
    TranspositionTable table(config::transposition_table_size);
}

U64 TranspositionTable::pack_data(const int depth, const HashFlag flag, const moves::Move best_move, const uint8_t age) {
    assert(depth >= 0 && depth <= 0xffff && "TT depth exceeds 16-bit packing");
    assert(static_cast<uint32_t>(flag) <= 0xff && "TT flag exceeds 8-bit packing");
    return (static_cast<U64>(best_move) & 0xffffffffULL)
        | ((static_cast<U64>(depth) & 0xffffULL) << 32)
        | ((static_cast<U64>(flag) & 0xffULL) << 48)
        | ((static_cast<U64>(age)) << 56);
}

void TranspositionTable::unpack_data(const U64 data, int& depth, HashFlag& flag, moves::Move& best_move, uint8_t& age) {
    best_move = static_cast<moves::Move>(data & 0xffffffffULL);
    depth = static_cast<int>((data >> 32) & 0xffffULL);
    flag = static_cast<HashFlag>((data >> 48) & 0xffULL);
    age = static_cast<uint8_t>(data >> 56);
}

TranspositionTable::TranspositionTable(const size_t mb_size) {
    size = (mb_size * 1024 * 1024) / sizeof(RawEntry);
    table = new RawEntry[size];
}

TranspositionTable::~TranspositionTable() {
    delete[] table;
}

void TranspositionTable::clear() const {
    for (size_t i = 0; i < size; i++) {
        table[i].data.store(0, std::memory_order_relaxed);
        table[i].score.store(0, std::memory_order_relaxed);
        table[i].check.store(0, std::memory_order_relaxed);
        table[i].key.store(0, std::memory_order_relaxed);
    }
}

void TranspositionTable::store(const U64 key, const int depth, const int score, const HashFlag flag, const moves::Move best_move, const uint8_t age) const {
    if (key == 0) return;
    RawEntry& entry = table[key % size];

    // Depth-preferred replacement within the current search generation.
    // The snapshot may be torn by a concurrent store; an invalid checksum
    // then simply means "overwrite".
    const U64 old_key = entry.key.load(std::memory_order_relaxed);
    const U64 old_data = entry.data.load(std::memory_order_relaxed);
    const uint32_t old_score = entry.score.load(std::memory_order_relaxed);
    const U64 old_check = entry.check.load(std::memory_order_relaxed);
    if (old_key != 0 && old_check == (old_key ^ old_data ^ old_score ^ SALT)) {
        const uint8_t stored_age = static_cast<uint8_t>(old_data >> 56);
        const int stored_depth = static_cast<int>((old_data >> 32) & 0xffffULL);
        if (stored_age == age && stored_depth > depth) return;
    }

    const U64 data = pack_data(depth, flag, best_move, age);
    const uint32_t packed_score = static_cast<uint32_t>(static_cast<int32_t>(score));
    // Payload first, key last: readers that see the key are guaranteed to see
    // the payload words of this store (or detect mixing via the checksum).
    entry.data.store(data, std::memory_order_relaxed);
    entry.score.store(packed_score, std::memory_order_relaxed);
    entry.check.store(key ^ data ^ packed_score ^ SALT, std::memory_order_relaxed);
    entry.key.store(key, std::memory_order_release);
}

void TranspositionTable::resize(const size_t mb_size) {
    delete[] table;
    size = (mb_size * 1024 * 1024) / sizeof(RawEntry);
    table = new RawEntry[size];
    clear();
}

bool TranspositionTable::probe(const U64 key, TTEntry& out) const {
    if (key == 0) return false;
    const RawEntry& entry = table[key % size];

    const U64 found_key = entry.key.load(std::memory_order_acquire);
    if (found_key != key) return false;
    const U64 data = entry.data.load(std::memory_order_relaxed);
    const uint32_t packed_score = entry.score.load(std::memory_order_relaxed);
    const U64 check = entry.check.load(std::memory_order_relaxed);
    // Torn read from a concurrent store: report a miss, never corrupt data.
    if (check != (found_key ^ data ^ packed_score ^ SALT)) return false;

    unpack_data(data, out.depth, out.flag, out.best_move, out.age);
    out.score = static_cast<int32_t>(packed_score);
    out.key = found_key;
    return true;
}
