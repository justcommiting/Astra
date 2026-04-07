# Astra Programming Language

Astra is an experimental language and runtime project (current binary version: `v0.1.0`).
This repository includes:

- a custom lexer, parser, semantic/type inference pass, and interpreter
- LLVM-backed JIT execution and AOT compilation
- ARC/region runtime primitives
- language docs, examples, benchmarks, and tests

## Build

### Requirements

- CMake 3.20+
- C++20 compiler (Clang or GCC)
- LLVM development package discoverable by CMake (`find_package(LLVM REQUIRED)`)

### Build Commands

Run from the `astra/` directory:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Binary output: `build/astra`

### Quick Start

```bash
./build/astra run examples/hello.astra
./build/astra examples/hello.astra
```

The second form is equivalent to `run`.

## CLI

Current command model:

- `run <file>` run a program (default command)
- `compile <file>` compile to an executable
- `repl` start interactive REPL
- `help` show usage

Global options:

- `--help`, `-h`
- `--version`, `-v`

Run options:

- `--tokens` print tokens
- `--ast` print AST summary
- `--ir` print generated LLVM IR
- `--interpret` force interpreter mode
- `--debug[=level]` where level is `error|warn|info|verbose|trace|arc`
- `--` pass remaining arguments to the Astra program

Compile options:

- `-o <file>` output file (default: input name without `.astra`)
- `-O<n>` optimization level (`0` to `3`, default `2`)
- `--tokens` print tokens before compile
- `--ast` print AST summary before compile

## Execution Behavior

- `run` uses LLVM JIT by default.
- If JIT initialization fails, Astra falls back to the interpreter.
- `--interpret` skips JIT and uses the interpreter directly.
- `compile` uses LLVM AOT compilation.

## Current Limitations

- Some stdlib-heavy programs are more reliable with `--interpret` due to incomplete JIT symbol coverage.
- Array/map literal and indexing behavior in JIT mode is still being improved.
- Some parsed language forms still have uneven runtime/codegen maturity.

## Testing

From `astra/build`:

```bash
ctest --output-on-failure
```

Example and benchmark harness:

```bash
./scripts/test_examples.sh
./scripts/test_examples.sh --syntax-only
./scripts/test_examples.sh --interpret
```

`scripts/test_examples.sh` runs files from `examples/` and `benchmarks/`.

## Repository Layout

```text
astra/
  src/         # compiler + runtime sources
  tests/       # unit/integration tests
  examples/    # sample programs
  benchmarks/  # benchmark programs
  docs/        # handbook and references
  scripts/     # utility/test scripts
```

## Documentation

- `docs/BEGINNER_HANDBOOK.md`
- `docs/LANGUAGE_REFERENCE.md`
- `docs/STDLIB_REFERENCE.md`
- `docs/CONTRIBUTING.md`
- `TEST_RESULTS.md`

## License

MIT (see `LICENSE`).