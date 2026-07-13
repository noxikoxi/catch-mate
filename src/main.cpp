#include "engine_init.h"
#include "evaluation.h"
#include "transposition_table.h"
#include "negamax.h"
#include "uci.h"
#include "config.h"

int main() {
    Engine::init();
    precompute_evaluation_masks();
    auto minimax_reset = [] {
        tt::table.clear();
        negamax::clear_history();
        clear_pawn_cache();
    };
    auto hash_option = [](const int value) {
        config::transposition_table_size = value;
        tt::table.resize(value);
    };
    UCIHandler uci(config::name, config::author, negamax::find_best_move, minimax_reset, hash_option, /*supports_depth=*/true);
    uci.loop();
    return 0;
}
