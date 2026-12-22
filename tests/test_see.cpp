#include <gtest/gtest.h>
#include "board.h"
#include "engine_init.h"
#include "evaluation.h"
#include "moves.h"

class SeeTest : public ::testing::Test {
protected:
    Board board;
    void SetUp() override {
        Engine::init();
    }
};

TEST_F(SeeTest, EnPassantWinsAPawn) {
    board.load_fen_position("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "e5d6")), 100);
}

TEST_F(SeeTest, DefendedEnPassantIsAnEvenTrade) {
    board.load_fen_position("4k3/2p5/8/3pP3/8/8/8/4K3 w - d6 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "e5d6")), 0);
}

TEST_F(SeeTest, QuietPromotionUndefendedWinsQueenMinusPawn) {
    board.load_fen_position("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "a7a8q")), 800);
}

TEST_F(SeeTest, QuietPromotionOntoAttackedSquareLosesPawn) {
    // Black rook on h8 attacks a8 unobstructed (black king on e6).
    board.load_fen_position("7r/P7/4k3/8/8/8/8/4K3 w - - 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "a7a8q")), -100);
}

TEST_F(SeeTest, QuietPromotionBackedByRookBehindPawnWinsRookMinusPawn) {
    // White rook on a1 x-rays through a7 pawn to defend a8 against h8 rook.
    board.load_fen_position("7r/P7/4k3/8/8/8/8/R3K3 w - - 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "a7a8q")), 400);
}

TEST_F(SeeTest, CapturePromotionOntoDefendedKnightWinsKnightMinusPawn) {
    // Black rook on h8 defends knight on b8 unobstructed.
    board.load_fen_position("1n5r/P7/4k3/8/8/8/8/4K3 w - - 0 1");
    EXPECT_EQ(see(board, moves::parse_string_to_move(board, "a7b8q")), 200);
}
