#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "search_worker.h"

namespace negamax {
    constexpr int MATE_VALUE = 30000;
    constexpr int MATE_THRESHOLD = 29000;

    moves::Move find_best_move(Board& b, int max_depth, int max_time_ms=10000, moves::Move last_move=0);
    // UCI "ponderhit": the time limit now counts from this moment.
    void on_ponderhit();
    // Clears per-thread history tables. Only safe when no search is running;
    // UCI enforces this via stop_and_join().
    void clear_history();
    // Mate-score ply adjustment for TT store/probe (exposed for testing).
    int score_to_tt(int score, int ply);
    int score_from_tt(int score, int ply);
    // Move ordering scorers (exposed for testing).
    int get_move_score(moves::Move move, moves::Move tt_move, int ply, const Board& b, moves::Move previous_move, const Worker& worker);
    int get_capture_score(moves::Move move, const Board& b);
}

#endif // SEARCH_H
