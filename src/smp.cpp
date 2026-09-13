#include <algorithm>
#include <mutex>

#include "smp.h"

namespace smp {
    namespace {
        std::atomic<int> num_threads{1};
        std::vector<std::unique_ptr<negamax::Worker>> workers;
        std::mutex pool_mutex;
    }

    void set_thread_count(const int n) {
        num_threads.store(std::clamp(n, 1, MAX_THREADS), std::memory_order_relaxed);
    }

    int thread_count() {
        return num_threads.load(std::memory_order_relaxed);
    }

    std::vector<std::unique_ptr<negamax::Worker>>& pool() {
        std::lock_guard<std::mutex> lock(pool_mutex);
        const int n = thread_count();
        if (static_cast<int>(workers.size()) != n) {
            workers.clear();
            workers.reserve(n);
            for (int i = 0; i < n; ++i) {
                auto w = std::make_unique<negamax::Worker>();
                w->thread_id = i;
                workers.push_back(std::move(w));
            }
        }
        return workers;
    }

    void clear_history() {
        std::lock_guard<std::mutex> lock(pool_mutex);
        for (auto& w : workers) w->clear_history_tables();
    }

    U64 total_nodes() {
        std::lock_guard<std::mutex> lock(pool_mutex);
        U64 total = 0;
        for (const auto& w : workers) total += w->nodes.load(std::memory_order_relaxed);
        return total;
    }

    int max_seldepth() {
        std::lock_guard<std::mutex> lock(pool_mutex);
        int depth = 0;
        for (const auto& w : workers) depth = std::max(depth, w->seldepth.load(std::memory_order_relaxed));
        return depth;
    }
}
