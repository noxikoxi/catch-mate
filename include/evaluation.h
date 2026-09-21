#ifndef EVALUATION_H
#define EVALUATION_H
#include <cstring>
#include "config.h"
#include "board.h"

constexpr int CAPTURES_VALUES[6] = { 100, 300, 300, 500, 900, 10000 };

// PeSTO's tables
constexpr int MG_PIECE_VALUES[6] = { 82, 337, 365, 477, 1025,  0};
constexpr int EG_PIECE_VALUES[6] = { 94, 281, 297, 512,  936,  0};

struct ScorePair {
    int mg;
    int eg;
};

struct PawnEntry {
    U64 key;      // Zobrist hash of a pawn structure
    int mg_score;
    int eg_score;
};

inline void clear_pawn_table(PawnEntry* table) {
    std::memset(table, 0, sizeof(PawnEntry) * config::PAWN_HASH_TABLE_SIZE);
}

void precompute_evaluation_masks();

int evaluate_board(const Board &b, PawnEntry* pawn_table);
// Static Exchange Evaluation
int see(const Board &b, moves::Move m);

#endif // EVALUATION_H