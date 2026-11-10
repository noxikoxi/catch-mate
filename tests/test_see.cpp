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
