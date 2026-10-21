#include "engine_init.h"
#include "evaluation.h"
#include "transposition_table.h"
#include "negamax.h"
#include "smp.h"
#include "uci.h"
#include "config.h"

int main() {
    Engine::init();
    precompute_evaluation_masks();
    auto minimax_reset = [] {
        tt::table.clear();
        negamax::clear_history();
    };
    auto hash_option = [](const int value) {
        config::transposition_table_size = value;
        tt::table.resize(value);
    };
    auto threads_option = [](const int value) {
        smp::set_thread_count(value);
    };
    UCIHandler uci(config::name, config::author, negamax::find_best_move, minimax_reset, hash_option, /*supports_depth=*/true, /*supports_multipv=*/false, threads_option, /*supports_threads=*/true, negamax::on_ponderhit, /*supports_ponder=*/true);
    uci.loop();
    return 0;
}
