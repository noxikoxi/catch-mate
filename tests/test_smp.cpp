#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

#include <gtest/gtest.h>
#include "board.h"
#include "config.h"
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

TEST_F(SmpTest, HelperThreadsContributeNodes) {    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR b KQkq - 0 1");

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

TEST_F(SmpTest, SingleThreadSearchIsDeterministic) {
    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR b KQkq - 0 1");
    smp::set_thread_count(1);

    // Killer moves are intentionally sticky across searches, so reset them
    // explicitly: determinism holds from identical full state.
    auto reset_state = [] {
        tt::table.clear();
        negamax::clear_history();
        auto& workers = smp::pool();
        std::memset(workers[0]->killer_moves, 0, sizeof(workers[0]->killer_moves));
    };

    reset_state();
    const moves::Move first_best = negamax::find_best_move(board, 4);
    const U64 first_nodes = smp::total_nodes();

    reset_state();
    const moves::Move second_best = negamax::find_best_move(board, 4);
    const U64 second_nodes = smp::total_nodes();

    EXPECT_EQ(first_best, second_best);
    EXPECT_EQ(first_nodes, second_nodes);
    EXPECT_GT(first_nodes, 0u);
}

TEST_F(SmpTest, MateScoreTTRoundtripPreservesDistance) {
    for (int ply = 0; ply <= 10; ++ply) {
        // Same-ply roundtrip must be exact, both sides.
        EXPECT_EQ(negamax::score_from_tt(negamax::score_to_tt(negamax::MATE_VALUE - 5, ply), ply),
                  negamax::MATE_VALUE - 5);
        EXPECT_EQ(negamax::score_from_tt(negamax::score_to_tt(-negamax::MATE_VALUE + 5, ply), ply),
                  -negamax::MATE_VALUE + 5);
        // Non-mate scores pass through untouched.
        EXPECT_EQ(negamax::score_to_tt(100, ply), 100);
        EXPECT_EQ(negamax::score_from_tt(100, ply), 100);
    }
    // Mate found 2 plies from root, probed 3 plies later: distance preserved.
    const int stored = negamax::score_to_tt(negamax::MATE_VALUE - 5, 2);
    EXPECT_EQ(negamax::score_from_tt(stored, 5), negamax::MATE_VALUE - 8);

    // End to end through the table: what helpers share must survive intact.
    tt::table.store(777, 4, stored, HashFlag::EXACT, 0x4242, 9);
    TTEntry out;
    ASSERT_TRUE(tt::table.probe(777, out));
    EXPECT_EQ(negamax::score_from_tt(out.score, 2), negamax::MATE_VALUE - 5);
}

TEST_F(SmpTest, ResizeClearAndThreadsBetweenSearches) {
    tt::table.resize(128);
    tt::table.clear();
    smp::set_thread_count(4);
    negamax::clear_history();

    board.reset_position();
    const moves::Move best = negamax::find_best_move(board, 2);
    EXPECT_NE(best, 0);

    // Restore defaults for subsequent tests / callers.
    tt::table.resize(config::transposition_table_size);
    smp::set_thread_count(1);
}
