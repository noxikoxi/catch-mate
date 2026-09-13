#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "search_worker.h"

namespace negamax {
    moves::Move find_best_move(Board& b, int max_depth, int max_time_ms=10000, moves::Move last_move=0);
    void clear_history();
}

#endif // SEARCH_H
