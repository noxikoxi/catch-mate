#ifndef SMP_H
#define SMP_H

#include <cstdint>
#include <memory>
#include <vector>

#include "search_worker.h"
#include "types.h"

namespace smp {
    constexpr int MAX_THREADS = 128;

    void set_thread_count(int n);
    int thread_count();

    // Pool of per-thread Workers with stable addresses. Resized lazily to
    // thread_count() on each call; must only be called when no search runs
    // (UCI never searches and resizes concurrently).
    std::vector<std::unique_ptr<negamax::Worker>>& pool();

    // Clears history tables of all pooled workers. Only safe when no search
    // is running; UCI enforces this via stop_and_join().
    void clear_history();

    // Aggregates across the pool; safe to call while helpers are searching.
    U64 total_nodes();
    int max_seldepth();
}

#endif // SMP_H
