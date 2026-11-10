#ifndef SEARCH_WORKER_H
#define SEARCH_WORKER_H

#include <atomic>
#include <cstring>

#include "config.h"
#include "evaluation.h"
#include "moves.h"

namespace negamax {
    constexpr int MAX_PLY = 128;
    constexpr int DEPTH_LIMIT = 128;
    // History scores are kept within +-MAX_HISTORY ("history gravity")
    constexpr int MAX_HISTORY = 3900;

    // Per-thread search state. Each SMP worker owns one instance; no member is
    // shared between threads, so the search can run without locks as long as
    // the transposition table itself is thread-safe.
    struct Worker {
        moves::Move killer_moves[MAX_PLY][2] = {};
        moves::Move counter_moves[64][64] = {};
        int history[2][64][64] = {};
        PawnEntry pawn_table[config::PAWN_HASH_TABLE_SIZE] = {};

        std::atomic<U64> nodes{0};
        std::atomic<int> seldepth{0};
        int thread_id = 0;

        // Resets history-like tables for a new game. Killer moves are
        // intentionally left sticky (matches pre-SMP behavior).
        // Only safe when no search is running on this Worker.
        void clear_history_tables() {
            std::memset(history, 0, sizeof(history));
            std::memset(counter_moves, 0, sizeof(counter_moves));
            std::memset(pawn_table, 0, sizeof(pawn_table));
        }

        void clear_search_stats() {
            nodes.store(0, std::memory_order_relaxed);
            seldepth.store(0, std::memory_order_relaxed);
        }
    };
}

#endif // SEARCH_WORKER_H
