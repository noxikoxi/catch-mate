#include <atomic>
#include <thread>
#include <vector>

#include <gtest/gtest.h>
#include "board.h"
#include "engine_init.h"
#include "evaluation.h"
#include "moves.h"
#include "negamax.h"
#include "smp.h"
#include "transposition_table.h"

class SmpTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        precompute_evaluation_masks();
        board.reset_position();
        smp::set_thread_count(1);
        tt::table.clear();
        negamax::clear_history();
    }
    void TearDown() override {
        smp::set_thread_count(1);
    }
};

TEST_F(SmpTest, TTStoreProbeRoundtrip) {
    TTEntry out;
    EXPECT_FALSE(tt::table.probe(0, out));
    EXPECT_FALSE(tt::table.probe(12345, out));

    tt::table.store(12345, 7, 250, HashFlag::EXACT, 0x1234, 3);
    ASSERT_TRUE(tt::table.probe(12345, out));
    EXPECT_EQ(out.depth, 7);
    EXPECT_EQ(out.score, 250);
    EXPECT_EQ(out.flag, HashFlag::EXACT);
    EXPECT_EQ(out.best_move, 0x1234);
    EXPECT_EQ(out.age, 3);

    // Depth-preferred replacement: shallower store in the same generation
    // must not overwrite.
    tt::table.store(12345, 5, 100, HashFlag::ALPHA, 0x5678, 3);
    ASSERT_TRUE(tt::table.probe(12345, out));
    EXPECT_EQ(out.depth, 7);
    EXPECT_EQ(out.score, 250);

    // New generation always replaces.
    tt::table.store(12345, 1, -50, HashFlag::BETA, 0x9abc, 4);
    ASSERT_TRUE(tt::table.probe(12345, out));
    EXPECT_EQ(out.depth, 1);
    EXPECT_EQ(out.score, -50);
    EXPECT_EQ(out.flag, HashFlag::BETA);
}

TEST_F(SmpTest, ConcurrentTTStressKeepsTableConsistent) {
    constexpr int kThreads = 8;
    constexpr int kOps = 20000;
    std::atomic<int> hits{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([t, &hits] {
            for (int i = 1; i <= kOps; ++i) {
                const U64 key = static_cast<U64>((i * 31 + t * 101) % 512 + 1);
                tt::table.store(key, i % 10, i - 10000, HashFlag::EXACT,
                                static_cast<moves::Move>(i), static_cast<uint8_t>(t));
                TTEntry out;
                if (tt::table.probe(key, out)) {
                    // Any validated hit must carry in-range fields.
                    EXPECT_GE(out.depth, 0);
                    EXPECT_LE(out.depth, 9);
                    EXPECT_TRUE(out.flag == HashFlag::EXACT ||
                                out.flag == HashFlag::ALPHA ||
                                out.flag == HashFlag::BETA);
                    hits.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }
    for (auto& th : threads) th.join();
    EXPECT_GT(hits.load(), 0);
}

TEST_F(SmpTest, ThreadsOneVsFourFindSameMate) {
    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR w KQkq - 0 1");

    smp::set_thread_count(1);
    const moves::Move best_single = negamax::find_best_move(board, 3);
    EXPECT_EQ(moves::to_string(best_single), "f3xf7");

    tt::table.clear();
    negamax::clear_history();
    smp::set_thread_count(4);
    const moves::Move best_multi = negamax::find_best_move(board, 3);
    EXPECT_EQ(best_multi, best_single);
}

TEST_F(SmpTest, HelperThreadsContributeNodes) {
    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR b KQkq - 0 1");

    smp::set_thread_count(1);
    negamax::find_best_move(board, 5);
    const U64 single_nodes = smp::total_nodes();
    EXPECT_GT(single_nodes, 0u);

    tt::table.clear();
    negamax::clear_history();
    smp::set_thread_count(4);
    negamax::find_best_move(board, 5);
    const U64 multi_nodes = smp::total_nodes();
    EXPECT_GE(multi_nodes, single_nodes);
}
