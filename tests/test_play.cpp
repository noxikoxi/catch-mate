#include <algorithm>
#include <gtest/gtest.h>
#include "board.h"
#include "engine_init.h"
#include "evaluation.h"
#include "moves.h"
#include "negamax.h"
#include "search_common.h"

using namespace negamax;

class PlayTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
        precompute_evaluation_masks();
        board.reset_position();
    }
};

TEST_F(PlayTest, SearchFindsMateInOne) {
    // Scholar's Mate position
    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR w KQkq - 0 1");
    const moves::Move best = find_best_move(board, 3);
    EXPECT_EQ(moves::to_string(best), "f3xf7");
}

TEST_F(PlayTest, SearchFindsMateInOneBlack) {
    board.load_fen_position("rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq - 0 1");
    const moves::Move best = find_best_move(board, 3);
    EXPECT_EQ(moves::to_string(best), "d8h4");
}

TEST_F(PlayTest, SearchFindsProtectMateInOneBlack) {
    board.load_fen_position("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR b KQkq - 0 1");
    const moves::Move best = find_best_move(board, 5);
    EXPECT_EQ(moves::to_string(best), "g8f6");
}

TEST_F(PlayTest, SearchFindsProtectMateInOne) {
    board.load_fen_position("rnb1kbnr/pppp1ppp/5q2/8/4pPP1/8/PPPPP2P/RNBQKBNR w KQkq - 0 1");
    const moves::Move best = find_best_move(board, 5);
    EXPECT_EQ(moves::to_string(best), "g1h3");
}

TEST_F(PlayTest, SearchSeesMateThroughChecks) {
    // Qe6+ Kh8 Nf7+ Kg8 Nxd8+ Kh8 Qe8#: every White move is a check
    board.load_fen_position("3r2k1/6pp/8/6N1/8/B7/4QPPP/6K1 w - - 0 1");

    int mate_in = 0;
    search::on_info = [&](const search::SearchInfo& info) { mate_in = info.mate_in; };
    const moves::Move best = find_best_move(board, 5);
    search::on_info = nullptr;

    EXPECT_EQ(moves::to_string(best, true), "e2e6");
    EXPECT_EQ(mate_in, 4);
}

TEST_F(PlayTest, SearchSetsLegalPonderMove) {
    const moves::Move best = find_best_move(board, 5);
    ASSERT_NE(best, 0);
    ASSERT_NE(search::ponder_move, 0);

    board.make_move(best);
    moves::MoveList replies;
    moves::generate_legal_moves(board, replies);
    EXPECT_NE(std::find(replies.begin(), replies.end(), search::ponder_move), replies.end());
}


TEST_F(PlayTest, SearchScoresRepetitionAsDraw) {
    // Black is lost, but Nc6-b8 brings back the starting position.
    board.load_fen_position("1n2k3/8/8/8/8/8/8/R2QK3 w - - 0 1");
    for (const auto* m : {"a1a2", "b8c6", "a2a1"}) {
        board.make_move(moves::parse_string_to_move(board, m));
    }

    int score = -1;
    search::on_info = [&](const search::SearchInfo& info) { score = info.score_cp; };
    const moves::Move best = find_best_move(board, 6);
    search::on_info = nullptr;

    EXPECT_EQ(moves::to_string(best, true), "c6b8");
    EXPECT_EQ(score, 0);
}
