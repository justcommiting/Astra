# Astra

Experimental programming language project with a custom frontend, interpreter, and LLVM-based codegen.

This repository currently contains:

- the language/compiler/runtime in `astra/`
- additional user-facing docs in `docs/`
- example Astra programs in `examples/`
- module examples in `modules/`
- VS Code language tooling in `vscode-astra/` and `vscode-extension/`

## Current Status

- Project version in CMake and CLI: `0.1.0`
- Primary binary target: `astra`
- CLI commands: `run`, `compile`, `repl`, `help`
- Top-level CMake can build with or without LLVM:
  - with LLVM: JIT and AOT compile paths are enabled
  - without LLVM: interpreter path still builds and runs
- `libcurl` is optional and enables networking-related features

## Build (Top-Level Workspace)

Requirements:

- CMake 3.20+
- C++20 compiler
- LLVM development package (optional but recommended)

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Common outputs in `build/`:

- `astra`
- `astra_lsp`
- `astra_tests`

## Quick Run

```bash
./build/astra run examples/debug_demo.astra
./build/astra examples/debug_demo.astra
```

Passing a file directly is equivalent to `run`.

## CLI Snapshot

Usage:

```text
./build/astra <command> [options]
```

Commands:

- `run <file>` run a program (default command)
- `compile <file>` compile to an executable
- `repl` start interactive REPL
- `help` show usage

Run options:

- `--tokens`
- `--ast`
- `--ir`
- `--interpret`
- `--debug[=level]` where level is `error|warn|info|verbose|trace|arc`
- `--` to pass remaining arguments to the Astra program

Compile options:

- `-o <file>` output file
- `-O<n>` optimization level (`0` to `3`, default `2`)
- `--tokens`
- `--ast`

Global options:

- `--help`, `-h`
- `--version`, `-v`

## Testing

From the root build directory:

```bash
cd build
ctest --output-on-failure
```

You can also run the discovered Catch2 binary directly:

```bash
./build/astra_tests
```

## Where To Read More

- Core language/compiler details: `astra/README.md`
- Root docs: `docs/README.md`
- Language handbook/reference inside `astra/docs/`:
  - `astra/docs/BEGINNER_HANDBOOK.md`
  - `astra/docs/LANGUAGE_REFERENCE.md`
  - `astra/docs/STDLIB_REFERENCE.md`

## Repository Layout

```text
Astra/
  CMakeLists.txt
  README.md
  astra/
  docs/
  examples/
  modules/
  vscode-astra/
  vscode-extension/
```

## License

MIT (see `astra/LICENSE` and repository license files).
