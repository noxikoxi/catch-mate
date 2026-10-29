<p align="center"><img src="assets/logo.svg" width="200" alt="CatchMate logo"></p>

# ♟️ ChessEngine — Minimax (catch-mate)

This repository contains the classical search engine for the ChessEngine project (developed as part of a Master's thesis): a **Negamax** search with alpha-beta pruning, a transposition table, and PeSTO-style position evaluation.

Board representation, move generation, and the UCI protocol live in the separate [`catch-chess-core`](https://github.com/noxikoxi/catch-chess-core) repository — this repo only implements the search and evaluation layer on top of it.

---

## 🔗 Relationship to catch-chess-core

The core engine is vendored as a git submodule at `.engine_core` and consumed as a Bazel module override:

```python
# MODULE.bazel
bazel_dep(name = "catch_chess_core", version = "1.0")
local_path_override(
    module_name = "catch_chess_core",
    path = "./.engine_core",
)
```

`.bazelrc` and `.bazelversion` are symlinked from `.engine_core/` so both repos always build with the same toolchain and Bazel version.

Because of the submodule, clone with:

```bash
git clone --recurse-submodules git@github.com:noxikoxi/catch-mate.git
# or, if already cloned:
git submodule update --init --recursive
```

---

## 🛠 System Requirements

### Bazel
The project strictly requires **Bazel version `8.5.1`** (defined in `.bazelversion`). Using [Bazelisk](https://github.com/bazelbuild/bazelisk) is highly recommended as it will automatically fetch and use the correct version.

```bash
# Linux / macOS (via npm)
npm install -g @bazel/bazelisk

# Or download the binary directly
curl -Lo bazelisk https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-amd64
chmod +x bazelisk
sudo mv bazelisk /usr/local/bin/bazel
```

> **Windows Note:** To avoid manual path configuration, run Bazel commands inside the **Developer PowerShell for VS**. This ensures all MSVC compiler and linker paths are properly loaded.

### Compiler
- **Linux / macOS:** Clang (configured automatically via `.bazelrc`).
- **Windows:** Clang-cl / MSVC.

---

## 🏗️ Project Structure

- **`engine_lib` (cc_library):** Negamax search, evaluation, and transposition table (`evaluation.cpp`, `negamax.cpp`, `transposition_table.cpp`). Links against `@catch_chess_core//src:engine_core`.
- **`chess_engine` (cc_binary):** The UCI entry point (`main.cpp`). Wires `engine_lib`'s search function into core's `UCIHandler`.

---

## 🚀 Building & Running

### Build everything
```bash
bazel build //...
```

### Build in release mode (recommended for real play/benchmarking)
```bash
bazel build --config=release //src:chess_engine
```

### Run
```bash
./bazel-bin/src/chess_engine
```

The engine speaks UCI and can be plugged into any chess GUI (e.g. Arena, CuteChess).

Configurable UCI options are defined in `include/config.h` (e.g. transposition table size via the `Hash` option).

---

## 🧪 Testing

```bash
# Run all tests
bazel test //...

# Play-out sanity tests (mate-in-one / defend-mate-in-one positions)
bazel test //tests:play
```

---

## 🔗 Useful Links

- [Bazel Documentation](https://bazel.build/docs)
- [Bazelisk — Bazel version manager](https://github.com/bazelbuild/bazelisk)
- [UCI Protocol Specification](https://www.chessprogramming.org/UCI)
- [catch-chess-core](https://github.com/noxikoxi/catch-chess-core)
