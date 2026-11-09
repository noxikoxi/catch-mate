#include <string>

#include "CLI/CLI.hpp"
#include "engine_init.h"
#include "evaluation.h"
#include "transposition_table.h"
#include "negamax.h"
#include "smp.h"
#include "tui.h"
#include "uci.h"
#include "config.h"

int main(int argc, char** argv) {
    CLI::App cli{"CatchMate chess engine. Speaks UCI unless --tui is given."};
    bool tui_mode = false;
    bool ascii = false;
    bool play_black = false;
    int movetime_ms = 1000;
    int threads = 1;
    std::string fen;
    cli.add_flag("--tui", tui_mode, "Play against the engine in a terminal UI");
    cli.add_flag("--ascii", ascii, "TUI: draw pieces as letters instead of chess symbols");
    cli.add_flag("--black", play_black, "TUI: play as Black");
    cli.add_option("--movetime", movetime_ms, "TUI: engine thinking time per move in milliseconds")
        ->check(CLI::PositiveNumber);
    cli.add_option("--threads", threads, "TUI: search threads")->check(CLI::Range(1, 128));
    cli.add_option("--fen", fen, "TUI: start from this position instead of the initial one");
    CLI11_PARSE(cli, argc, argv);

    Engine::init();
    precompute_evaluation_masks();
    auto minimax_reset = [] {
        tt::table.clear();
        negamax::clear_history();
    };

    if (tui_mode) {
        smp::set_thread_count(threads);
        tui::TuiOptions options;
        options.engine_name = config::name;
        options.search = negamax::find_best_move;
        options.new_game = minimax_reset;
        options.think_time_ms = movetime_ms;
        options.play_black = play_black;
        options.ascii = ascii;
        options.fen = fen;
        return tui::run_tui(options);
    }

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
