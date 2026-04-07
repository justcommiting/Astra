# Astra Benchmark Suite

This benchmark suite measures Astra's performance across different execution modes:
- **Interpreter** - Tree-walking interpretation
- **JIT** - LLVM-based Just-In-Time compilation
- **AOT** - Ahead-Of-Time compilation to native executable

## Quick Start

```bash
# Build Astra
cd build
cmake ..
make

# Run all benchmarks
./scripts/run_benchmarks.sh

# Run specific mode
./scripts/run_benchmarks.sh interpret
./scripts/run_benchmarks.sh jit
./scripts/run_benchmarks.sh aot
```

## Benchmarks

### Game of Life (`game_of_life.astra`)
Conway's cellular automaton simulation.
- **Measures:** Grid operations, nested loops, conditional logic
- **Workload:** 100 generations on 50x50 grid
- **Key operations:** `Grid.new`, `grid_get`, `grid_set`, nested for-loops

### Fibonacci (`fibonacci.astra`)
Recursive and iterative Fibonacci calculation.
- **Measures:** Function call overhead, recursion, arithmetic
- **Workload:** fib(20) recursive, fib(1000) iterative
- **Key operations:** Function calls, recursion, loops

### JSON Parse (`json_parse.astra`)
JSON-like string building and map operations.
- **Measures:** String operations, map creation/access
- **Workload:** Build 1000-entry map, construct JSON string
- **Key operations:** String concat, map operations

### File I/O (`file_io.astra`)
File read/write and string processing.
- **Measures:** File operations, string manipulation
- **Workload:** Generate 10000 lines, substring operations
- **Key operations:** `read_file`, `write_file`, string slicing

## Output Format

```
========================================
  Astra Benchmark Suite
========================================

Mode: all
Iterations: 3
Benchmarks: game_of_life fibonacci json_parse file_io

--- Interpreter Mode ---

Benchmark                Time (ms)
---------                -------
game_of_life                1250
fibonacci                    890
json_parse                   450
file_io                      320

--- JIT Mode ---
...

=== Performance Comparison ===

Benchmark            Interpret         JIT         AOT
---------            ---------         ---         ---
game_of_life            1250ms       450ms       380ms
                       (2.78x)      (3.29x)
...
```

## Metrics

### Execution Time
- Measured in milliseconds
- Average of 3 iterations
- Includes startup time

### Memory Usage
- Peak RSS (Resident Set Size)
- Platform-dependent (uses `ps` on macOS/Linux)

## Adding New Benchmarks

1. Create benchmark file in `benchmarks/`:
   ```astra
   // benchmarks/my_benchmark.astra
   fn main() {
       // Your benchmark code
   }
   ```

2. Add to `scripts/run_benchmarks.sh`:
   ```bash
   BENCHMARKS=(
       "game_of_life"
       "fibonacci"
       "my_benchmark"  # Add here
   )
   ```

3. Run the suite to see results.

## Benchmark Guidelines

- **Deterministic:** Use fixed seeds for random data
- **Measurable:** Run long enough to measure (>100ms)
- **Realistic:** Represent actual workloads
- **Isolated:** Each benchmark should be independent

## Interpreting Results

### Speedup Calculation
```
Speedup = Interpreter Time / Optimized Time
```

A speedup of 2.0x means the optimized mode is twice as fast.

### Expected Results
- **JIT:** 2-5x speedup over interpreter
- **AOT:** 3-10x speedup over interpreter
- Memory usage should be similar across modes

## Troubleshooting

### "Astra binary not found"
Build Astra first:
```bash
cd build && cmake .. && make
```

### "Benchmark not found"
Ensure the benchmark file exists in `benchmarks/` directory.

### JIT not available
Some builds may not have LLVM support. Check with:
```bash
./astra --version
```

## Results History

Results are saved to `benchmarks/results_YYYYMMDD_HHMMSS.txt`.

Compare runs over time to track performance improvements:
```bash
ls -la benchmarks/results_*.txt
diff benchmarks/results_20240101_120000.txt benchmarks/results_20240601_120000.txt
```
