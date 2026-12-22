#include <iostream>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>
#include <vector>
#include "evaluation.h"
#include "moves.h"
#include "transposition_table.h"
#include "config.h"
#include "negamax.h"
#include "search_worker.h"
#include "smp.h"

#include "search_common.h"

namespace negamax {
    // start_time feeds info time/nps; clock_start_ns drives the time limit and is
    // reset on ponderhit from the UCI thread while workers read it.
    std::chrono::steady_clock::time_point start_time;
    std::atomic<int64_t> clock_start_ns{0};
    long time_limit_ms = 2000;

    int64_t now_ns() {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    uint8_t global_age = 0;


    void clear_history() {
        smp::clear_history();
    }

    int score_to_tt(const int score, const int ply) {
        if (score > MATE_THRESHOLD)  return score + ply;
        if (score < -MATE_THRESHOLD) return score - ply;
        return score;
    }

    int score_from_tt(const int score, const int ply) {
        if (score > MATE_THRESHOLD)  return score - ply;
        if (score < -MATE_THRESHOLD) return score + ply;
        return score;
    }

    void check_time(const Worker& worker, const int nodes_check=config::CHECK_TIME_AFTER_NODES) {
        if ((worker.nodes.load(std::memory_order_relaxed) & (nodes_check - 1)) == 0) {
            if (search::pondering.load(std::memory_order_acquire)) return;
            const int64_t elapsed_ms = (now_ns() - clock_start_ns.load(std::memory_order_relaxed)) / 1'000'000;
            if (elapsed_ms >= time_limit_ms) {
                search::stop_search = true;
            }
        }
    }

    void on_ponderhit() {
        clock_start_ns.store(now_ns(), std::memory_order_relaxed);
    }

    // Least-Valuable-Attacker values for MVV-LVA (King capped so KxQ > PxP).
    constexpr int LVA_VALUES[6] = { 100, 300, 300, 500, 900, 950 };

    inline bool is_quiet_flag(const moves::MoveFlag flag) {
        return flag != moves::CAPTURE && flag != moves::EN_PASSANT && flag < moves::PROMOTION_KNIGHT;
    }

    // Moves Ordering
    // TT Move: 100,000
    // Queen Promotions: 15,900 - 16,900
    // Underpromotions: 15,000
    // Winning Captures: 10,000 - 18,900
    // Killer Moves: 9,000 - 9,500
    // Countermoves: 8,000
    // History Moves:  100 - 7,900
    // Losing Trades: 0 - 100
    int get_move_score(const moves::Move move, const moves::Move tt_move, const int ply, const Board& b, const moves::Move previous_move, const Worker& worker) {
        if (move == tt_move) return 100000;

        const auto flag = moves::get_flag(move);
        const auto from = moves::get_from(move);
        const auto to = moves::get_to(move);
        const bool is_capture = (flag == moves::CAPTURE || flag == moves::EN_PASSANT);

        // Promotions are good
        if (flag >= moves::PROMOTION_KNIGHT) {
            if (flag == moves::PC_QUEEN) return 16000 + CAPTURES_VALUES[b.get_piece_board()[to]];
            if (flag == moves::PROMOTION_QUEEN) return 15900;
            return 15000;
        }

        // MVV-LVA (most valuable victim - least valuable attacker) with SEE
        if (is_capture) {
            const auto trade_gain = see(b, move);
            if (trade_gain < 0) return std::max(0, 100 + trade_gain);
            return 10000 + trade_gain;
        }
        // Killer moves
        if (move == worker.killer_moves[ply][0]) return 9500;
        if (move == worker.killer_moves[ply][1]) return 9000;

        if (previous_move != 0) {
            if (move == worker.counter_moves[moves::get_from(previous_move)][moves::get_to(previous_move)]) {
                return 8000;
            }
        }

        // Quiet moves from history
        return 4000 + worker.history[b.color_to_move][from][to];
    }

    // Moves h towards +-MAX_HISTORY by bonus, slower the closer it already is
    void update_history(Worker& worker, const int color, const moves::Move m, const int bonus) {
        int& h = worker.history[color][moves::get_from(m)][moves::get_to(m)];
        h += bonus - h * std::abs(bonus) / MAX_HISTORY;
    }

    int get_capture_score(const moves::Move move, const Board& b) {
        const auto flag = moves::get_flag(move);

        if (flag >= moves::PROMOTION_KNIGHT) {
            if (flag == moves::PC_QUEEN) return 11000 + CAPTURES_VALUES[b.get_piece_board()[moves::get_to(move)]];
            if (flag == moves::PROMOTION_QUEEN) return 10900;
            return 500 + CAPTURES_VALUES[moves::get_promoted_piece(flag)];
        }

        if (flag == moves::EN_PASSANT) {
            // Pawn is a victim and attacker
            return 1000 + (CAPTURES_VALUES[PAWN] * 10) - LVA_VALUES[PAWN];
        }

        // MVV-LVA
        const auto from = moves::get_from(move);
        const auto to = moves::get_to(move);

        const PIECE_TYPE attacker = b.get_piece_board()[from];
        const PIECE_TYPE victim = b.get_piece_board()[to];

        return 1000 + (CAPTURES_VALUES[victim] * 10) - LVA_VALUES[attacker];
    }

    int quiescence(Board &b, int alpha, const int beta, const int ply, Worker& worker) {
        check_time(worker, config::CHECK_TIME_AFTER_NODES / 2);
        if (search::stop_search) return alpha;
        worker.nodes.fetch_add(1, std::memory_order_relaxed);
        if (ply > worker.seldepth.load(std::memory_order_relaxed)) worker.seldepth.store(ply, std::memory_order_relaxed);
        if (ply >= MAX_PLY - 1) return evaluate_board(b, worker.pawn_table);

        // In check standing pat is not an option: search every evasion, none means mate
        if (b.is_in_check()) {
            moves::MoveList evasions;
            moves::generate_legal_moves(b, evasions);
            if (evasions.size() == 0) return -MATE_VALUE + ply;

            for (const auto m : evasions) {
                b.make_move(m);
                const int score = -quiescence(b, -beta, -alpha, ply+1, worker);
                b.unmake_move(m);

                if (score >= beta) { return beta;}
                if (score > alpha) { alpha = score;}
            }
            return alpha;
        }

        const int eval = evaluate_board(b, worker.pawn_table);

        // beta cutoff
        if (eval >= beta) { return beta;}
        if (alpha < eval) { alpha = eval;}

        moves::MoveList captures;
        moves::generate_moves_qsearch(b, captures);

        int scores[moves::MAX_LEGAL_MOVES];
        const int captures_count = captures.size();
        for (int i = 0; i < captures_count; ++i) {
            scores[i] = get_capture_score(captures.moves[i], b);
        }

        for (int i = 0; i < captures_count; ++i) {
            int best_idx = i;
            int best_score = scores[i];
            for (int j = i + 1; j < captures_count; ++j) {
                if (scores[j] > best_score) {
                    best_score = scores[j];
                    best_idx = j;
                }
            }
            if (best_idx != i) {
                std::swap(scores[i], scores[best_idx]);
                std::swap(captures.moves[i], captures.moves[best_idx]);
            }

            const moves::Move m = captures.moves[i];

            // Skip losing trades
            if (see(b, m) < 0) continue;

            b.make_move(m);

            if (b.is_square_attacked(b.king_sq[b.color_to_move ^ 1], b.color_to_move)) {
                b.unmake_move(m);
                continue;
            }

            const int score = -quiescence(b, -beta, -alpha, ply+1, worker);
            b.unmake_move(m);

            if (score >= beta) { return beta;}
            if (score > alpha) { alpha = score;}
        }

        return alpha;
    }

    int negamax(Board &b, int depth, const int ply, int alpha, const int beta, Worker& worker, const moves::Move previous_move=0) {
        check_time(worker);
        if (search::stop_search) return alpha;
        worker.nodes.fetch_add(1, std::memory_order_relaxed);

        // Draw
        if (ply > 0 && (b.is_repetition(1) || b.is_fifty_moves())) {
            return 0;
        }

        // Ply-indexed tables end at MAX_PLY, and check extensions can push a line past the nominal depth
        if (ply >= MAX_PLY - 1) return evaluate_board(b, worker.pawn_table);

        // --- CHECK EXTENSION ---
        // Never stop at the horizon while in check: search the evasions one ply deeper
        const bool in_check = b.is_in_check();
        if (in_check) ++depth;

        const int old_alpha = alpha;
        TTEntry tt_entry;
        const bool tt_hit = tt::table.probe(b.hash(), tt_entry);
        if (tt_hit && tt_entry.depth >= depth) {
            const int tt_score = score_from_tt(tt_entry.score, ply);

            if (tt_entry.flag == HashFlag::EXACT) {return tt_score;}
            if (tt_entry.flag == HashFlag::ALPHA && tt_score <= alpha) {return alpha;}
            if (tt_entry.flag == HashFlag::BETA && tt_score >= beta) {return beta;}
        }

        // --- REVERSE FUTILITY PRUNING (Static Null Move Pruning) ---
        // Should work only on low depth
        if (depth <= 3 && !in_check && std::abs(beta) < MATE_THRESHOLD) {
            const int margin = config::RFP_MARGIN_BASE * depth; // Error margin, depending on depth
            if (evaluate_board(b, worker.pawn_table) - margin >= beta) {
                return beta; // Cutoff: Position is so good, that probably we will win every move
            }
        }

        // --- NULL MOVE PRUNING ---
        if (depth >= 3 && ply > 0 && !in_check) {
            // Avoid NMP with only pawns and king position
            const U64 pieces = b.occupied_bitboards[b.color_to_move];
            const U64 pawns = b.get_piece_bitboard(b.color_to_move, PAWN);
            const U64 king = b.get_piece_bitboard(b.color_to_move, KING);

            if ((pieces ^ (pawns | king)) != 0) {
                b.make_null_move();
                // Standard reduction in depth r=2
                const int score = -negamax(b, depth - 3, ply + 1, -beta, -beta+1, worker);
                b.unmake_null_move();

                if (score >= beta) {
                    // Do not trust in mates, when pruning
                    return score >= MATE_THRESHOLD ? beta : score;
                }
            }
        }

        if (depth <= 0) {
            return quiescence(b, alpha, beta, ply, worker);
        }

        const moves::Move tt_move = tt_hit ? tt_entry.best_move : 0;
        moves::MoveList list;
        moves::generate_legal_moves(b, list);

        if (list.size() == 0) { // No legal moves, game over
            return in_check ? (-MATE_VALUE + ply) : 0;
        }

        // Points for moves (stack-allocated to avoid per-node heap allocations)
        int scores[moves::MAX_LEGAL_MOVES];
        const int move_count = list.size();
        for (int i = 0; i < move_count; ++i) {
            scores[i] = get_move_score(list.moves[i], tt_move, ply, b, previous_move, worker);
        }

        moves::Move best_move = 0;
        int best_score = -MATE_VALUE - 1;

        // main loop
        for (int i = 0; i < move_count; ++i) {
            int best_idx = i;
            int best_move_score = scores[i];
            for (int j = i + 1; j < move_count; ++j) {
                if (scores[j] > best_move_score) {
                    best_move_score = scores[j];
                    best_idx = j;
                }
            }
            if (best_idx != i) {
                std::swap(scores[i], scores[best_idx]);
                std::swap(list.moves[i], list.moves[best_idx]);
            }
            const auto m = list.moves[i];
            const auto flag = moves::get_flag(m);
            int score = 0;

            b.make_move(m);

            // --- Principle Variation Search ---
            if (i == 0) {
                // First move with full window (never re-search with identical window)
                score = -negamax(b, depth - 1, ply + 1, -beta, -alpha, worker, m);
            } else {
                // --- LATE MOVE REDUCTION ---
                const bool can_reduce = depth >= 3 && i >= 4 &&
                                        is_quiet_flag(flag) &&
                                        m != worker.killer_moves[ply][0] && m != worker.killer_moves[ply][1] &&
                                        !b.is_in_check();
                if (can_reduce) {
                    const int reduction = (i > 12) ? 2 : 1; // Reduce more for very late moves
                    score = -negamax(b, depth - 1 - reduction, ply + 1, -alpha - 1, -alpha, worker, m);
                    // Verify reduced fail-high at full depth (even in zero-window nodes)
                    if (score > alpha) {
                        score = -negamax(b, depth - 1, ply + 1, -alpha - 1, -alpha, worker, m);
                    }
                } else {
                    // Without depth reduction, still null window from PVS
                    score = -negamax(b, depth - 1, ply + 1, -alpha - 1, -alpha, worker, m);
                }

                // Full-window re-search when a null-window move improves alpha inside a PV window
                if (score > alpha && score < beta) {
                    score = -negamax(b, depth - 1, ply + 1, -beta, -alpha, worker, m);
                }
            }

            b.unmake_move(m);

            if (score > best_score) {
                best_score = score;
                best_move = m;
            }

            if (score >= beta) {
                if (is_quiet_flag(flag)) {
                    if (worker.killer_moves[ply][0] != m) {
                        worker.killer_moves[ply][1] = worker.killer_moves[ply][0];
                        worker.killer_moves[ply][0] = m;
                    }

                    // Reward the cutoff move, penalise the quiet moves tried before it
                    const int bonus = std::min(depth * depth, MAX_HISTORY / 4);
                    update_history(worker, b.color_to_move, m, bonus);
                    for (int j = 0; j < i; ++j) {
                        if (is_quiet_flag(moves::get_flag(list.moves[j]))) {
                            update_history(worker, b.color_to_move, list.moves[j], -bonus);
                        }
                    }

                    if (previous_move != 0) {
                        worker.counter_moves[moves::get_from(previous_move)][moves::get_to(previous_move)] = m;
                    }
                }

                tt::table.store(b.hash(), depth, score_to_tt(beta, ply), HashFlag::BETA, m, global_age);
                return beta;
            }
            if (score > alpha) {
                alpha = score;
            }
        }

        HashFlag flag;
        if (best_score <= old_alpha) flag = HashFlag::ALPHA;
        else if (best_score >= beta) flag = HashFlag::BETA;
        else flag = HashFlag::EXACT;

        tt::table.store(b.hash(), depth, score_to_tt(best_score, ply), flag, best_move, global_age);

        return best_score;
    }

    std::vector<moves::Move> get_pv_moves(Board& b, const int depth) {
        std::vector<moves::Move> pv;

        for (int i = 0; i < depth; i++) {
            TTEntry pv_entry;
            if (!tt::table.probe(b.hash(), pv_entry) || pv_entry.best_move == 0) break;
            b.make_move(pv_entry.best_move);
            pv.push_back(pv_entry.best_move);
        }

        for (int i = static_cast<int>(pv.size()) - 1; i >= 0; --i) {
            b.unmake_move(pv[i]);
        }

        return pv;
    }

    void print_uci_info(const search::SearchInfo& info) {
        std::cout << "info depth " << info.depth << " "
            << " seldepth " << info.seldepth << " ";
        if (info.mate_in != 0) std::cout << "score mate " << info.mate_in;
        else std::cout << "score cp " << info.score_cp;

        std::cout << " nodes " << info.nodes
            << " nps " << info.nps
            << " time " << info.time_ms
            << " pv ";
        for (const auto m : info.pv) std::cout << moves::to_string(m, true) << " ";
        std::cout << std::endl;
    }

    moves::Move find_ponder_move(Board& b, const moves::Move best) {
        if (best == 0) return 0;
        b.make_move(best);
        TTEntry entry;
        const moves::Move ponder = tt::table.probe(b.hash(), entry) ? entry.best_move : 0;
        b.unmake_move(best);
        return ponder;
    }

    // Iterative-deepening driver shared by the master and Lazy SMP helpers.
    // The master (is_master) owns UCI info output and the legacy search::
    // mirrors; helpers search silently on their own Board copy and contribute
    // via the shared transposition table. base_delta jitters the aspiration
    // window per thread so helpers explore a slightly different tree.
    moves::Move iterative_deepening(Board& b, Worker& worker, const int effective_max_depth, const bool is_master, int base_delta) {
        moves::Move best_move_so_far = 0;
        int last_score = 0;
        int alpha = -MATE_VALUE;
        int beta = MATE_VALUE;
        int delta = base_delta;

        // Use Iterative Deepening
        for (int depth = 1; depth <= effective_max_depth; ++depth) {
            worker.seldepth.store(0, std::memory_order_relaxed);
            // --- ASPIRATION WINDOW LOGIC ---
            if (depth >= 5) {
                alpha = last_score - delta;
                beta = last_score + delta;
            }

            while (true) {
                const int score = negamax(b, depth, 0, alpha, beta, worker);
                if (search::stop_search) break;

                if (score <= alpha) {
                    // fail-low: The position is worse than we thought.
                    alpha = std::max(-MATE_VALUE, alpha - delta);

                    if (alpha <= -MATE_THRESHOLD) {
                        alpha = -MATE_VALUE;
                        if (score <= -MATE_VALUE) break;
                    }
                    delta += delta / 2;
                }else if (score >= beta) {
                    // fail-high: The position is better than we thought.
                    beta = std::min(MATE_VALUE, beta + delta);

                    if (beta > MATE_THRESHOLD) {
                        beta = MATE_VALUE;
                        if (score >= MATE_VALUE) break;
                    }
                    delta += delta / 2;
                }else {
                    last_score = score;
                    delta = base_delta;
                    break;
                }
                // If the window becomes too large, just do a full search
                if (delta > 2500) {
                    alpha = -MATE_VALUE;
                    beta = MATE_VALUE;
                }
            }

            if (search::stop_search) break;
            if (worker.seldepth.load(std::memory_order_relaxed) < depth) worker.seldepth.store(depth, std::memory_order_relaxed);

            if (is_master) {
                // Mirror stats into the legacy globals consumed by UCI output
                // and bench(); with helpers running this is the pool aggregate.
                search::nodes = smp::total_nodes();
                search::max_seldepth = smp::max_seldepth();

                if (search::on_info || config::verbose) {
                    const auto end_time = std::chrono::steady_clock::now();
                    const auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

                    search::SearchInfo info;
                    info.depth = depth;
                    info.seldepth = search::max_seldepth;
                    info.score_cp = last_score;
                    if (std::abs(last_score) > MATE_THRESHOLD) {
                        const int mate_in_moves = (MATE_VALUE - std::abs(last_score) + 1) / 2;
                        info.mate_in = last_score > 0 ? mate_in_moves : -mate_in_moves;
                    }
                    info.nodes = search::nodes;
                    info.nps = diff > 0 ? (search::nodes * 1000) / diff : search::nodes;
                    info.time_ms = static_cast<int>(diff);
                    info.pv = get_pv_moves(b, depth);

                    if (search::on_info) search::on_info(info);
                    else print_uci_info(info);
                }
            }

            TTEntry root_entry;
            if (tt::table.probe(b.hash(), root_entry)) {
                best_move_so_far = root_entry.best_move;
            }
        }
        return best_move_so_far;
    }

    namespace {
        // Joins helper threads on scope exit, even when the master unwinds.
        struct JoinGuard {
            std::vector<std::thread>& threads;
            ~JoinGuard() { for (auto& t : threads) if (t.joinable()) t.join(); }
        };
    }

    moves::Move find_best_move(Board &b, const int max_depth, const int max_time_ms, [[maybe_unused]] const moves::Move last_move) {
        auto& workers = smp::pool();
        const int num_threads = static_cast<int>(workers.size());
        for (auto& w : workers) w->clear_search_stats();
        search::nodes = 0;
        search::max_seldepth = 0;
        search::stop_search = false;
        time_limit_ms = max_time_ms;
        start_time = std::chrono::steady_clock::now();
        clock_start_ns.store(now_ns(), std::memory_order_relaxed);
        ++global_age;

        // Cap the requested depth: ply indexes fixed-size tables (e.g.
        // killer_moves[MAX_PLY]), so searching beyond MAX_PLY is out of bounds.
        const int effective_max_depth = std::min(max_depth, MAX_PLY - 1);

        moves::Move best_move_so_far = 0;
        if (num_threads == 1) {
            best_move_so_far = iterative_deepening(b, *workers[0], effective_max_depth, true, 50);
        } else {
            // Snapshot one Board per helper BEFORE spawning: helpers must not
            // copy `b` concurrently with the master mutating it (vector
            // reallocation inside Board::history would race).
            std::vector<Board> copies(num_threads - 1, b);
            std::vector<std::thread> helpers;
            helpers.reserve(num_threads - 1);
            JoinGuard guard{helpers};
            for (int i = 1; i < num_threads; ++i) {
                helpers.emplace_back([&, i] {
                    // A failing helper must fail the search, not terminate
                    // the process (e.g. bad_alloc from per-node vectors).
                    try {
                        iterative_deepening(copies[i - 1], *workers[i], effective_max_depth, false, 50 + 25 * i);
                    } catch (...) {
                        search::stop_search = true;
                    }
                });
            }
            best_move_so_far = iterative_deepening(b, *workers[0], effective_max_depth, true, 50);
        }

        // Final mirror so bench()/callers see the aggregate count.
        search::nodes = smp::total_nodes();
        search::max_seldepth = smp::max_seldepth();

        if (best_move_so_far == 0) {
            TTEntry root_entry;
            if (tt::table.probe(b.hash(), root_entry)) best_move_so_far = root_entry.best_move;
        }
        if (best_move_so_far == 0) {
            moves::MoveList list;
            moves::generate_legal_moves(b, list);
            if (list.size() == 0) return 0; // Terminal at root: no legal moves.
            return list.moves[0];
        }
        search::ponder_move = find_ponder_move(b, best_move_so_far);
        return best_move_so_far;
    }
}
