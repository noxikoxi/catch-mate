#include "evaluation.h"
#include "bitboard.h"

// To inverse positions
constexpr int INVERSE_POS[64] = {
    56, 57, 58, 59, 60, 61, 62, 63,
    48, 49, 50, 51, 52, 53, 54, 55,
    40, 41, 42, 43, 44, 45, 46, 47,
    32, 33, 34, 35, 36, 37, 38, 39,
    24, 25, 26, 27, 28, 29, 30, 31,
    16, 17, 18, 19, 20, 21, 22, 23,
     8,  9, 10, 11, 12, 13, 14, 15,
     0,  1,  2,  3,  4,  5,  6,  7,
};

// PST (Piece-Square Tables)
// They are in a human-readable form: idx 0 = A8
// PeSTO Tables (Middle Game)
constexpr int mg_pawn_table[64] = {
      0,   0,   0,   0,   0,   0,  0,   0,
     98, 134,  61,  95,  68, 126, 34, -11,
     -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
      0,   0,   0,   0,   0,   0,  0,   0,
};

constexpr int mg_knight_table[64] = {
    -167, -89, -34, -49,  61, -97, -15, -107,
     -73, -41,  72,  36,  23,  62,   7,  -17,
     -47,  60,  37,  65,  84, 129,  73,   44,
      -9,  17,  19,  53,  37,  69,  18,   22,
     -13,   4,  16,  13,  28,  19,  21,   -8,
     -23,  -9,  12,  10,  19,  17,  25,  -16,
     -29, -53, -12,  -3,  -1,  18, -14,  -19,
    -105, -21, -58, -33, -17, -28, -19,  -23,
};

constexpr int mg_bishop_table[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21,
};

constexpr int mg_rook_table[64] = {
     32,  42,  32,  51, 63,  9,  31,  43,
     27,  32,  58,  62, 80, 67,  26,  44,
     -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26,
};

constexpr int mg_queen_table[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50,
};

constexpr int mg_king_table[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14,
};

// PeSTO Tables (End Game)
constexpr int eg_pawn_table[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0,
};

constexpr int eg_knight_table[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64,
};

constexpr int eg_bishop_table[64] = {
    -14, -21, -11,  -8, -7,  -9, -17, -24,
     -8,  -4,   7, -12, -3, -13,  -4, -14,
      2,  -8,   0,  -1, -2,   6,   0,   4,
     -3,   9,  12,   9, 14,  10,   3,   2,
     -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17,
};

constexpr int eg_rook_table[64] = {
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
     7,  7,  7,  5,  4,  -3,  -5,  -3,
     4,  3, 13,  1,  2,   1,  -1,   2,
     3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20,
};

constexpr int eg_queen_table[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41,
};

constexpr int eg_king_table[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

// Single Pawn Masks
constexpr U64 pawn_neighboring_cols[8] = {
    COLS_MASKS[1],
    COLS_MASKS[0] | COLS_MASKS[2],
    COLS_MASKS[1] | COLS_MASKS[3],
    COLS_MASKS[2] | COLS_MASKS[4],
    COLS_MASKS[3] | COLS_MASKS[4],
    COLS_MASKS[4] | COLS_MASKS[5],
    COLS_MASKS[5] | COLS_MASKS[6],
    COLS_MASKS[6]
};

// values for passed pawns per row (0-7)
constexpr int passed_pawn_bonus[2][8] = {
    {0, 0, 10, 20, 40, 60, 100, 0}, // MG
    {0, 0, 15, 30, 60, 160, 260, 0} // EG
};

constexpr int chain_bonus[2][8] = {
    {0, 3, 6, 9, 12, 15, 18, 0}, // MG
    {0, 5, 10, 12, 15, 20, 25, 0} // EG
};

constexpr int shield_penalty[3] = { 0, 10, 30 };
constexpr int storm_penalty[8] = { 0, 50, 30, 15, 5, 0, 0, 0 };

// Tables with wighted attack points for king safety
constexpr int attack_weight[6] = {
    0,      // NO_PIECE
    0,      // PAWN
    2,      // KNIGHT
    2,      // BISHOP
    3,      // ROOK
    5       // QUEEN
};

// Table to get score from cummulative attack points on king
static const int safety_table[100] = {
    0,  0,   1,   2,   3,   5,   7,   9,  12,  15,
  18,  22,  26,  30,  35,  39,  44,  50,  56,  62,
  68,  75,  82,  85,  89,  97, 105, 113, 122, 131,
 140, 150, 169, 180, 191, 202, 213, 225, 237, 248,
 260, 272, 283, 295, 307, 319, 330, 342, 354, 366,
 377, 389, 401, 412, 424, 436, 448, 459, 471, 483,
 494, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500
};

// [piece_type][mobility_range][phase: 0-MG, 1-EG]
// mobility range: 0, 1, 2, 4, 8, 12
constexpr int mobility_points[4][6][2] = {
    { // 1: KNIGHT
            {-10, -20}, {-10, -15}, {0, 0}, {10, 10}, {15, 15}, {20, 20}
    },
    { // 2: BISHOP
            {-10, -20}, {-10, -15}, {0, 0}, {15, 15}, {24, 28}, {28, 35}
    },
    { // 3: ROOK
            {-10, -20}, {-5, -15}, {0, 0}, {15, 20}, {28, 42}, {35, 60}
    },
    { // 4: QUEEN
            {-5, -15}, {-5, -10}, {0, 0}, {10, 15}, {20, 35}, {40, 60}
    },
};

alignas(64) U64 passed_pawn_cols_masks[2][64] = {};
constexpr unsigned int PHT_MASK = config::PAWN_HASH_TABLE_SIZE - 1;

void precompute_evaluation_masks() {
    // passed_pawn_cols_masks
    for (int sq = 0; sq < 64; ++sq) {
        const int row = sq / 8;
        const int col = sq % 8;
        const U64 adjacent_files = COLS_MASKS[col] | pawn_neighboring_cols[col];

        // WHITE
        U64 white_rows_ahead = 0;
        for (int next_row = row + 1; next_row < 8; ++next_row) {
            white_rows_ahead |= ROWS_MASKS[next_row];
        }
        passed_pawn_cols_masks[WHITE][sq] = adjacent_files & white_rows_ahead;

        // BLACK
        U64 black_rows_ahead = 0;
        for (int next_row = row - 1; next_row >= 0; --next_row) {
            black_rows_ahead |= ROWS_MASKS[next_row];
        }
        passed_pawn_cols_masks[BLACK][sq] = adjacent_files & black_rows_ahead;
    }
}

constexpr int knight_phase = 1;
constexpr int bishop_phase = 1;
constexpr int rook_phase = 2;
constexpr int queen_phase = 4;
constexpr int total_phase = 24;

inline int calculate_phase(const Board &b) {
    int phase = 0;
    phase += count_bits(b.get_piece_bitboard(WHITE, KNIGHT) | b.get_piece_bitboard(BLACK, KNIGHT)) * knight_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, BISHOP) | b.get_piece_bitboard(BLACK, BISHOP)) * bishop_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, ROOK)   | b.get_piece_bitboard(BLACK, ROOK))   * rook_phase;
    phase += count_bits(b.get_piece_bitboard(WHITE, QUEEN)  | b.get_piece_bitboard(BLACK, QUEEN))  * queen_phase;
    return phase;
}

inline int get_phase_score(const int mg_score, const int eg_score, const int phase) {
    return (mg_score * phase + eg_score * (total_phase - phase)) / total_phase;
}

template<PIECE_TYPE T, COLOR C>
void add_value_from_table(U64 bb, int &mg, int &eg) {
    int delta_mg = 0, delta_eg = 0;
    while (bb) {
        auto sq = get_lsb_index(bb);
        if constexpr (C == WHITE) {
            sq = INVERSE_POS[sq];
        }
        if constexpr (T == PAWN) {
            delta_mg += mg_pawn_table[sq];
            delta_eg += eg_pawn_table[sq];
        } else if constexpr (T == ROOK) {
            delta_mg += mg_rook_table[sq];
            delta_eg += eg_rook_table[sq];
        } else if constexpr (T == QUEEN) {
            delta_mg += mg_queen_table[sq];
            delta_eg += eg_queen_table[sq];
        } else if constexpr (T == BISHOP) {
            delta_mg += mg_bishop_table[sq];
            delta_eg += eg_bishop_table[sq];
        } else if constexpr (T == KNIGHT) {
            delta_mg += mg_knight_table[sq];
            delta_eg += eg_knight_table[sq];
        }
        unset_lsb(bb);
    }

    if constexpr (C == WHITE) {
        mg += delta_mg;
        eg += delta_eg;
    }else {
        mg -= delta_mg;
        eg -= delta_eg;
    }
}

template<COLOR C>
void add_king_value(U64 bb, int &mg, int &eg) {
    while (bb) {
        int sq = get_lsb_index(bb);
        if constexpr (C == WHITE) {
            sq = INVERSE_POS[sq];
            mg += mg_king_table[sq];
            eg += eg_king_table[sq];
        }else {
            mg -= mg_king_table[sq];
            eg -= eg_king_table[sq];
        }
        unset_lsb(bb);
    }
}

int get_mobility_index(const int count) {
    if (count <= 2) return count; // 0, 1, 2
    if (count <= 4) return 3;    // 3-4
    if (count <= 8) return 4;    // 5-8
    return 5;                    // 9+
}

template<PIECE_TYPE T, COLOR C>
void add_mobility_score(const Board &b, const U64 mobility_area, int& mg, int& eg) {
    const U64 occupancy = b.occupied_bitboards[BOTH];
    U64 pieces = b.get_piece_bitboard(C, T);
    while (pieces) {
        const auto sq = static_cast<SQUARE>(get_lsb_index(pieces));

        U64 attacks = 0;
        if constexpr (T == KNIGHT)      attacks = knight_attacks[sq];
        else if constexpr (T == BISHOP) attacks = get_bishop_attacks(sq, occupancy);
        else if constexpr (T == ROOK)   attacks = get_rook_attacks(sq, occupancy);
        else if constexpr (T == QUEEN)  attacks = get_queen_attacks(sq, occupancy);

        // Free spaces that piece can move to
        const auto move_count = count_bits(attacks & mobility_area);
        const auto moves_idx = get_mobility_index(move_count);

        if constexpr (C == WHITE) {
            mg += mobility_points[T-1][moves_idx][0]; // Middle game points
            eg += mobility_points[T-1][moves_idx][1]; // End game points
        }else {
            mg -= mobility_points[T-1][moves_idx][0]; // Middle game points
            eg -= mobility_points[T-1][moves_idx][1]; // End game points
        }

        unset_lsb(pieces);
    }
}

template<COLOR C>
void add_all_mobility(const Board& b, int &mg, int &eg) {
    const auto enemy_color = static_cast<COLOR>(C ^ 1);
    const U64 mobility_area = ~(b.occupied_bitboards[C] | get_pawn_attacks(b.get_piece_bitboard(enemy_color, PAWN), enemy_color));

    add_mobility_score<KNIGHT, C>(b, mobility_area, mg, eg);
    add_mobility_score<BISHOP, C>(b, mobility_area, mg, eg);
    add_mobility_score<ROOK, C>(b, mobility_area, mg, eg);
    add_mobility_score<QUEEN, C>(b, mobility_area, mg, eg);
}

// Relative row for a pawn (how close one is to promotion)
inline int get_relative_row(const int square, const COLOR c) {
    const int row = square / 8;
    return (c == WHITE) ? row : 7 - row;
}

// This function converts 64 bits pawns bitboard to 8bit (only columns with pawns)
inline uint8_t get_cols_mask(U64 pawns) {
    pawns |= pawns >> 8;
    pawns |= pawns >> 16;
    pawns |= pawns >> 32;
    return static_cast<uint8_t>(pawns); // Only last 8 bits
}

// Passed pawn (no opponents in front on the same and adjacent cols)
template <COLOR C>
U64 get_passed_pawns_mask(const Board& b, U64 my_pawns) {
    const U64 enemy_pawns = b.get_piece_bitboard(static_cast<COLOR>(C ^ 1), PAWN);
    U64 passed = 0;

    while (my_pawns) {
        const int sq = get_lsb_index(my_pawns);
        if (!(enemy_pawns & passed_pawn_cols_masks[C][sq])) {
            passed |= (1ULL << sq);
        }
        unset_lsb(my_pawns);
    }
    return passed;
}

template <COLOR C>
ScorePair evaluate_pawns(const Board& b) {
    const U64 pawns = b.get_piece_bitboard(C, PAWN);
    int mg = 0, eg = 0;
    if (!pawns) return {0 ,0};

    //  Duo (Phalanx) - Two pawns in the same row
    const U64 duo_mask = ((pawns << 1) & ~COLS_MASKS[0]) |
                         ((pawns >> 1) & ~COLS_MASKS[7]);
    const U64 duo_pawns = pawns & duo_mask;

    // Pawn Chain (Defended) - Protected pawns
    // Check which squares are attacked by our pawns
    // and see if any of our other pawns stand there.
    U64 chain_pawns = 0;
    if constexpr (C == WHITE) {
        chain_pawns = pawns & (((pawns << 7) & ~COLS_MASKS[7]) | ((pawns << 9) & ~COLS_MASKS[0]));
    } else {
        chain_pawns = pawns & (((pawns >> 7) & ~COLS_MASKS[0]) | ((pawns >> 9) & ~COLS_MASKS[7]));
    }

    // Passed Pawns
    const U64 passed_pawns = get_passed_pawns_mask<C>(b, pawns);

    // Duo Passed Pawns
    const U64 duo_passed = passed_pawns & duo_pawns;

    // Single Passed Pawn
    const U64 single_passed = passed_pawns ^ duo_passed;

    // --- Calculate Score  ---

    // Score Chain
    U64 temp = chain_pawns;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += chain_bonus[0][row];
        eg += chain_bonus[1][row];
        unset_lsb(temp);
    }

    // Score Single Passed
    temp = single_passed;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += passed_pawn_bonus[0][row];
        eg += passed_pawn_bonus[1][row];
        unset_lsb(temp);
    }

    // Score Duo
    temp = duo_pawns;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);

        // Duo is strong in MG for center control
        mg += 3 + row;
        eg += 2 + row;
        unset_lsb(temp);
    }

    // Score Duo Passed
    temp = duo_passed;
    while (temp) {
        const int sq = get_lsb_index(temp);
        const int row = get_relative_row(sq, C);
        mg += passed_pawn_bonus[0][row] + 15;
        eg += passed_pawn_bonus[1][row] + 25;
        unset_lsb(temp);
    }

    const auto pawns_cols = get_cols_mask(pawns);
    const int total_pawn_count = count_bits(pawns);
    const int cols_with_pawns_count = count_bits(pawns_cols);

    // Doubled
    if (const int doubled_count = total_pawn_count - cols_with_pawns_count; doubled_count > 0) {
        mg -= doubled_count * 10;
        eg -= doubled_count * 15;
    }

    // Pawn Islands
    const uint8_t islands_mask = pawns_cols & ~(pawns_cols << 1);
    if (const int n_islands = count_bits(islands_mask); n_islands > 1) {
        mg += (n_islands - 1) * -6;
        eg += (n_islands - 1) * -10;
    }

    // Isolated Pawns
    const uint8_t left_neighbors = pawns_cols << 1;
    const uint8_t right_neighbors = pawns_cols >> 1;
    uint8_t isolated_cols = pawns_cols & ~(left_neighbors | right_neighbors);

    while (isolated_cols) {
        const int col = get_lsb_index(isolated_cols);
        const int count_in_col = count_bits(pawns & COLS_MASKS[col]);

        mg -= count_in_col * 8;
        eg -= count_in_col * 12;

        isolated_cols &= (isolated_cols - 1);
    }

    return {mg, eg};
}

ScorePair get_pawn_score(const Board& b, PawnEntry* pawn_table) {
    const U64 key = b.pawns_hash();
    const auto idx = key & PHT_MASK;

    if (pawn_table[idx].key == key) {
        // Return from cache
        return {pawn_table[idx].mg_score, pawn_table[idx].eg_score};
    }

    // Not in cache, need calculations
    const ScorePair white = evaluate_pawns<WHITE>(b);
    const ScorePair black = evaluate_pawns<BLACK>(b);

    const int total_mg = white.mg - black.mg;
    const int total_eg = white.eg - black.eg;

    // Store in memory
    pawn_table[idx].key = key;
    pawn_table[idx].mg_score = total_mg;
    pawn_table[idx].eg_score = total_eg;

    return {total_mg, total_eg};
}

// -- KING SAFETY ---

template <COLOR C>
int evaluate_pawn_pos_penalty(const int king_row, const int king_col, const int king_sq, const U64 my_pawns, const U64 enemy_pawns) {
    // After castling king should have pawns in front
    int penalty = 0;
    const U64 storm_zone = passed_pawn_cols_masks[C][king_sq];
    int no_shield_pawns_count = (king_col == 0 || king_col == 7) ? 2 : 3;

    // Rows in front of the King (distance from king in rows)
    const int r1 = (C == WHITE) ? king_row + 1 : king_row - 1;
    const int r2 = (C == WHITE) ? king_row + 2 : king_row - 2;

    if (r1 < 0 || r1 > 7) return 0;

    // Check Shield
    if (const auto p_bb_1 = my_pawns & storm_zone & ROWS_MASKS[r1]; p_bb_1) {
        const auto pawns_count = count_bits(p_bb_1);
        no_shield_pawns_count -= pawns_count;
    }
    if (const auto p_bb_2 = my_pawns & storm_zone & ROWS_MASKS[r2]; p_bb_2) {
        const auto pawns_count = count_bits(p_bb_2);
        no_shield_pawns_count -= pawns_count;
        penalty += pawns_count * shield_penalty[1];
    }

    penalty += no_shield_pawns_count * shield_penalty[2];

    // Check Pawn Storm
    U64 stormers = enemy_pawns & storm_zone;

    while (stormers) {
        const int sq = get_lsb_index(stormers);
        const int row = sq / 8;
        penalty += storm_penalty[std::abs(row - king_row)];
        unset_lsb(stormers);
    }

    return penalty;
}

template <COLOR C>
int evaluate_king_safety(const Board& b) {
    int score = 0;
    const int king_sq = b.king_sq[C];
    const int king_col = king_sq % 8;
    const int king_row = king_sq / 8;

    const auto pawns = b.get_piece_bitboard(C, PAWN);
    const auto enemy_pawns = b.get_piece_bitboard(static_cast<COLOR>(C^1), PAWN);

    // Pawn Shield & Pawn Storm
    // King's Side & Queen's Side
    if (king_col <= 2 || king_col >= 5) {
        score -= evaluate_pawn_pos_penalty<C>(king_row, king_col, king_sq, pawns, enemy_pawns);
    }else {
        // King in center
        // Penalty for no castling
        score -= 25;
    }

    // Attacker Count
    const auto enemy = static_cast<COLOR>(C ^ 1);
    const U64 king_zone = king_attacks[king_sq];
    const U64 occupancy = b.occupied_bitboards[BOTH];

    int attack_units = 0;
    int attackers_count = 0;

    // Need to consider attacks from every opponent's piece

    // KNIGHTS
    U64 knights = b.get_piece_bitboard(enemy, KNIGHT);
    while (knights) {
        if (const int sq = get_lsb_index(knights); knight_attacks[sq] & king_zone) {
            attack_units += attack_weight[KNIGHT];
            attackers_count++;
        }
        unset_lsb(knights);
    }

    // BISHOPS
    U64 bishops = b.get_piece_bitboard(enemy, BISHOP);
    while (bishops) {
        if (const int sq = get_lsb_index(bishops); get_bishop_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[BISHOP];
            attackers_count++;
        }
        unset_lsb(bishops);
    }

    // ROOKS
    U64 rooks = b.get_piece_bitboard(enemy, ROOK);
    while (rooks) {
        if (const int sq = get_lsb_index(rooks); get_rook_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[ROOK];
            attackers_count++;
        }
        unset_lsb(rooks);
    }

    // QUEENS
    U64 queens = b.get_piece_bitboard(enemy, QUEEN);
    while (queens) {
        if (const int sq = get_lsb_index(queens); get_queen_attacks(sq, occupancy) & king_zone) {
            attack_units += attack_weight[QUEEN];
            attackers_count++;
        }
        unset_lsb(queens);
    }

    // Only one attacker is not important
    if (attackers_count > 1) {
        // Table index safety
        if (attack_units > 99) attack_units = 99;
        score -= safety_table[attack_units];
    }

    return score;
}

int evaluate_board(const Board &b, PawnEntry* pawn_table) {
    int mg=0, eg=0;
    const int phase = calculate_phase(b);
    for (int type = PAWN; type <= QUEEN; ++type) {
        const auto w_pieces_count = count_bits(b.get_piece_bitboard(WHITE, static_cast<PIECE_TYPE>(type)));
        const auto b_pieces_count = count_bits(b.get_piece_bitboard(BLACK, static_cast<PIECE_TYPE>(type)));
        mg +=  w_pieces_count * MG_PIECE_VALUES[type];
        mg -=  b_pieces_count * MG_PIECE_VALUES[type];

        eg += w_pieces_count * EG_PIECE_VALUES[type];
        eg -= b_pieces_count * EG_PIECE_VALUES[type];
    }
    // PST
    add_value_from_table<PAWN, WHITE>(b.get_piece_bitboard(WHITE, PAWN), mg, eg);
    add_value_from_table<KNIGHT, WHITE>(b.get_piece_bitboard(WHITE, KNIGHT), mg, eg);
    add_value_from_table<BISHOP, WHITE>(b.get_piece_bitboard(WHITE, BISHOP), mg, eg);
    add_value_from_table<ROOK, WHITE>(b.get_piece_bitboard(WHITE, ROOK), mg, eg);
    add_value_from_table<QUEEN, WHITE>(b.get_piece_bitboard(WHITE, QUEEN), mg, eg);

    add_value_from_table<PAWN, BLACK>(b.get_piece_bitboard(BLACK, PAWN), mg, eg);
    add_value_from_table<KNIGHT, BLACK>(b.get_piece_bitboard(BLACK, KNIGHT), mg, eg);
    add_value_from_table<BISHOP, BLACK>(b.get_piece_bitboard(BLACK, BISHOP), mg, eg);
    add_value_from_table<ROOK, BLACK>(b.get_piece_bitboard(BLACK, ROOK), mg, eg);
    add_value_from_table<QUEEN, BLACK>(b.get_piece_bitboard(BLACK, QUEEN), mg, eg);

    add_king_value<WHITE>(b.get_piece_bitboard(WHITE, KING), mg, eg);
    add_king_value<BLACK>(b.get_piece_bitboard(BLACK, KING), mg, eg);

    // MOBILITY
    add_all_mobility<WHITE>(b, mg, eg);
    add_all_mobility<BLACK>(b, mg, eg);

    // PAWNS and PAWNS STRUCTURE
    const ScorePair pawn_score = get_pawn_score(b, pawn_table);
    mg += pawn_score.mg;
    eg += pawn_score.eg;

    // King Safety (should not be calculated in late game)
    if (phase >= 4) {
        mg +=  evaluate_king_safety<WHITE>(b);
        mg -=  evaluate_king_safety<BLACK>(b);
    }
    // Negamax variant: * -1 for black
    const auto total_score = get_phase_score(mg, eg, phase);
    return (b.color_to_move == WHITE) ? total_score : -total_score;
}

// --- Functions For SEE ---

// attackers - squares from which pieces are attacking
U64 get_least_valuable_attacker(const U64 attackers, const COLOR color, const Board& b, PIECE_TYPE& found_type) {
    for (int piece = PAWN; piece <= KING; ++piece) {
        const auto pt = static_cast<PIECE_TYPE>(piece);
        if ( const U64 subset = attackers & b.get_piece_bitboard(color, pt) ) {
            found_type = pt;
            return subset & -subset; // Single bit
        }
    }
    return 0; // No attackers found
}

int see(const Board &b, const moves::Move m) {
    const auto from = moves::get_from(m);
    const auto to = moves::get_to(m);
    const auto flag = moves::get_flag(m);

    const auto piece_board = b.get_piece_board();
    // En passant captures a pawn that is not on the target square
    const PIECE_TYPE captured = (flag == moves::EN_PASSANT) ? PAWN : piece_board[to];
    const PIECE_TYPE promoted = moves::get_promoted_piece(flag);
    PIECE_TYPE attacker = (promoted != NO_PIECE) ? promoted : piece_board[from];

    auto occ = b.occupied_bitboards[BOTH];
    auto attackers = b.get_attackers_at_square(to, occ);

    U64 from_bb = 1ULL << from;
    const U64 x_ray_pieces = b.get_combined_bitboard(
        PAWN, BISHOP, ROOK, QUEEN, PAWN + 6, BISHOP + 6, ROOK + 6, QUEEN + 6);

    // Gain array to store potential score at each step
    int gain[32], d = 0;
    gain[0] = (captured == NO_PIECE) ? 0 : CAPTURES_VALUES[captured];
    if (promoted != NO_PIECE) {
        gain[0] += CAPTURES_VALUES[promoted] - CAPTURES_VALUES[PAWN];
    }

    // Simulate trades
    do {
        d++;
        gain[d] = CAPTURES_VALUES[attacker] - gain[d - 1];

        // Update bitboards
        attackers ^= from_bb;
        occ ^= from_bb;

        // Update new attacks (x-ray attacks)
        if (from_bb & x_ray_pieces) {
            attackers |= b.get_sliding_attackers(to, occ);
        }

        attackers &= occ;

        from_bb = get_least_valuable_attacker(attackers, static_cast<COLOR>((b.color_to_move + d) % 2), b, attacker);
    } while (from_bb);

    // Backtrack gains
    while (--d > 0) {
        gain[d-1] = -std::max(-gain[d-1], gain[d]);
    }
    return gain[0];
}
