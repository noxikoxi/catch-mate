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
    const std::string best_str = moves::to_string(best);
    EXPECT_TRUE(best_str == "g8f6" || best_str == "d8f6" || best_str == "d8e7")
        << "Expected a sound defense to Qxf7#, got: " << best_str;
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

TEST_F(PlayTest, MoveAndCaptureScoringRanksQueenPromoCaptureAndKingCaptures) {
    // Non-check position with PC_QUEEN (d7xc8q), PROMOTION_QUEEN (d7d8q), PROMOTION_KNIGHT (d7d8n),
    // KxR (e1xf2), PxP (b2xc3), QxP (c1xc3).
    board.load_fen_position("2r1k3/3P4/8/8/8/2p5/1P3r2/2Q1K3 w - - 0 1");

    const moves::Move pc_queen   = moves::parse_string_to_move(board, "d7c8q");
    const moves::Move promo_q    = moves::parse_string_to_move(board, "d7d8q");
    const moves::Move promo_n    = moves::parse_string_to_move(board, "d7d8n");
    const moves::Move k_takes_r  = moves::parse_string_to_move(board, "e1f2");
    const moves::Move p_takes_p  = moves::parse_string_to_move(board, "b2c3");
    const moves::Move q_takes_p  = moves::parse_string_to_move(board, "c1c3");

    ASSERT_NE(pc_queen, 0);
    ASSERT_NE(promo_q, 0);
    ASSERT_NE(promo_n, 0);
    ASSERT_NE(k_takes_r, 0);
    ASSERT_NE(p_takes_p, 0);
    ASSERT_NE(q_takes_p, 0);

    // Quiescence capture ordering: PC_QUEEN > PROMOTION_QUEEN > KxR > PxP > QxP > underpromo
    EXPECT_GT(get_capture_score(pc_queen, board), get_capture_score(promo_q, board));
    EXPECT_GT(get_capture_score(promo_q, board), get_capture_score(k_takes_r, board));
    EXPECT_GT(get_capture_score(k_takes_r, board), get_capture_score(p_takes_p, board));
    EXPECT_GT(get_capture_score(p_takes_p, board), get_capture_score(q_takes_p, board));
    EXPECT_GT(get_capture_score(q_takes_p, board), get_capture_score(promo_n, board));

    // Main search move ordering: PC_QUEEN > PROMOTION_QUEEN > underpromo
    Worker worker;
    EXPECT_GT(get_move_score(pc_queen, 0, 0, board, 0, worker),
              get_move_score(promo_q, 0, 0, board, 0, worker));
    EXPECT_GT(get_move_score(promo_q, 0, 0, board, 0, worker),
              get_move_score(promo_n, 0, 0, board, 0, worker));

    // Also verify KxQ > PxP when White king captures an adjacent queen.
    board.load_fen_position("4k3/8/8/8/8/2p5/1P3q2/4K3 w - - 0 1");
    const moves::Move k_takes_q = moves::parse_string_to_move(board, "e1f2");
    const moves::Move pxp_ref = moves::create_move(B2, C3, moves::CAPTURE);
    ASSERT_NE(k_takes_q, 0);
    EXPECT_GT(get_capture_score(k_takes_q, board), get_capture_score(pxp_ref, board));
}
