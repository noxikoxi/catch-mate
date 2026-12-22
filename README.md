<p align="center"><img src="assets/logo.svg" width="200" alt="CatchMate logo"></p>

# ♟️ CatchMate (`catch-mate`)

A classical **C++23** UCI chess engine originally developed as part of the Master's thesis *"Implementation and Comparative Analysis of Chess Algorithms"* and actively maintained since. Built around **Negamax with alpha-beta pruning (PVS)**, **Lazy SMP** multithreading, a lockless transposition table, and a tapered hand-crafted evaluation.

Board representation, move generation, the UCI protocol, and the terminal UI live in the separate [`catch-chess-core`](https://github.com/noxikoxi/catch-chess-core) repository — this repo implements the search, evaluation, transposition table, and multithreading layer on top of it.

---

## 🧭 Project Ecosystem

| Repository | Role |
|---|---|
| **[`catch-chess-core`](https://github.com/noxikoxi/catch-chess-core)** | Shared C++23 core: bitboards, move generation, hashing, UCI, Perft, bench, FTXUI terminal UI. |
| **[`catch-mate`](https://github.com/noxikoxi/catch-mate)** *(this repo)* | Classical alpha-beta chess engine (Negamax + PVS, Lazy SMP, PeSTO-based eval, pondering). |
| **[`catch-path`](https://github.com/noxikoxi/catch-path)** | AlphaZero-style MCTS + residual CNN engine (LibTorch) with a Python training pipeline. |

---

## ✨ Features & Strength

- **Search:** Iterative deepening, Negamax with Principal Variation Search (PVS), aspiration windows, null move pruning, reverse futility pruning, late move reductions (LMR), check extensions, quiescence search with SEE pruning and check evasions, draw detection (repetition & 50-move rule).
- **Move Ordering:** TT move, promotions, winning/equal captures by Static Exchange Evaluation (SEE), killer moves, counter-move heuristic, history heuristic (with history gravity), losing captures.
- **Evaluation:** Tapered middlegame/endgame evaluation with PeSTO piece-square tables, piece mobility, pawn structure (passed, connected, chains, phalanx, doubled, isolated, islands) with per-thread pawn hash table, and middlegame king safety (pawn shield, storm, attacker units).
- **Multithreading & UCI:** Lockless thread-safe transposition table (`Hash`), **Lazy SMP** (`Threads`), **Pondering** (`Ponder`), `Move Overhead`, deterministic `bench`, and a built-in interactive terminal UI (`--tui`).
- **Estimated Strength:** ~2283 Elo (CCRL 40/15 gauntlet in v1.0) with +27 Elo improvement in v1.4.0 self-play, plus multithreading and pondering gains in real play.

Prebuilt binaries for Linux (`x86_64`) and macOS (`arm64`) are published on the [GitHub Releases](https://github.com/noxikoxi/catch-mate/releases) page.

---

## 🔗 Relationship to `catch-chess-core`

The core library is vendored as a git submodule at `.engine_core` and consumed as a Bazel module override (`MODULE.bazel`). `.bazelrc` and `.bazelversion` are symlinked from `.engine_core/` so both repositories always build with the same toolchain and Bazel version.

Clone with submodules initialized:

```bash
git clone --recurse-submodules https://github.com/noxikoxi/catch-mate.git
# or, if already cloned:
git submodule update --init --recursive
```

> **Windows Note:** Because `.bazelrc` and `.bazelversion` are git symlinks, enable symlink support when cloning on Windows (requires Developer Mode or an elevated shell):
> ```powershell
> git clone -c core.symlinks=true --recurse-submodules https://github.com/noxikoxi/catch-mate.git
> ```

---

## 🛠 System Requirements

### Bazel
The project requires **Bazel `8.5.1`** (pinned in `.bazelversion`). Using [Bazelisk](https://github.com/bazelbuild/bazelisk) is recommended so the right version is fetched automatically:

```bash
# macOS
brew install bazelisk

# Linux / macOS (via npm)
npm install -g @bazel/bazelisk
```

### Compiler & Platform Notes
- **macOS (Apple Silicon):** `.bazelrc` expects Homebrew LLVM (`brew install llvm`) and targets Apple Silicon (`-mcpu=apple-m1`). To build with Apple's system Clang instead, pass `--repo_env=CC=/usr/bin/clang`.
- **Linux (x86_64):** Clang (`CC=clang`) on a CPU supporting `BMI2` and `POPCNT` (`-mbmi2 -mpopcnt`).
- **Windows:** Clang-cl / MSVC — run Bazel inside **Developer PowerShell for VS** so compiler and linker paths are loaded.

---

## 🏗️ Project Structure

- **`//src:engine_lib`** (`cc_library`): Negamax search, evaluation, lockless transposition table, and Lazy SMP worker pool (`evaluation.cpp`, `negamax.cpp`, `transposition_table.cpp`, `smp.cpp`). Links against `@catch_chess_core//src:engine_core`.
- **`//src:chess_engine`** (`cc_binary`): Entry point (`src/main.cpp`) supporting both UCI protocol mode and interactive `--tui` mode.

---

## 🚀 Building & Running

### Build in release mode (recommended for real play and benchmarking)
```bash
bazel build --config=release //src:chess_engine
```

### Run in UCI mode
```bash
./bazel-bin/src/chess_engine
```
The engine speaks UCI and plugs into any chess GUI (e.g., CuteChess, Arena, Nibbler). Supported UCI options: `Hash` (128–16384 MB), `Threads` (1–128), `Ponder`, `Move Overhead`. You can also run `bench` from the UCI prompt.

### Play in the Terminal UI (`--tui`)
```bash
./bazel-bin/src/chess_engine --tui --movetime 1000 --threads 4
```
Additional TUI flags: `--black` (play as Black), `--fen "<FEN>"` (custom starting position), `--ascii` (ASCII pieces instead of Unicode glyphs).

---

## 🧪 Testing

```bash
# Run all tests
bazel test //...

# Individual test suites
bazel test //tests:play   # mate-in-one / tactical sanity tests
bazel test //tests:see    # Static Exchange Evaluation tests
bazel test //tests:smp    # Lazy SMP thread-safety tests
```

---

## 📄 License

Licensed under the [MIT License](LICENSE).

---

## 🔗 Useful Links

- [catch-chess-core](https://github.com/noxikoxi/catch-chess-core)
- [catch-path](https://github.com/noxikoxi/catch-path)
- [Bazel Documentation](https://bazel.build/docs)
- [Bazelisk — Bazel version manager](https://github.com/bazelbuild/bazelisk)
- [UCI Protocol Specification](https://www.chessprogramming.org/UCI)
