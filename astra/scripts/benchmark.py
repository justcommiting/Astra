#!/usr/bin/env python3
"""
Astra Benchmark Suite - Python Runner
Provides more accurate timing and memory measurement than bash.

Usage:
    python3 scripts/benchmark.py [--mode all|interpret|jit|aot]
"""

import os
import sys
import subprocess
import time
import statistics
import argparse
from pathlib import Path
from datetime import datetime
from dataclasses import dataclass
from typing import List, Dict, Optional

# Configuration
ROOT_DIR = Path(__file__).parent.parent
BUILD_DIR = ROOT_DIR / "build"
BENCHMARK_DIR = ROOT_DIR / "benchmarks"
ASTRA_BIN = BUILD_DIR / "astra"

BENCHMARKS = [
    "game_of_life",
    "fibonacci",
    "json_parse",
    "file_io",
]

DEFAULT_ITERATIONS = 3


@dataclass
class BenchmarkResult:
    name: str
    mode: str
    time_ms: float
    memory_kb: int = 0
    output: str = ""
    error: str = ""


def check_astra() -> bool:
    """Check if Astra binary exists."""
    if not ASTRA_BIN.exists():
        print(f"Error: Astra binary not found at {ASTRA_BIN}")
        print("Please build Astra first: cd build && cmake .. && make")
        return False
    return True


def get_memory_usage(pid: int) -> int:
    """Get memory usage of a process in KB (platform-specific)."""
    try:
        import resource
        # Get max RSS in KB
        usage = resource.getrusage(resource.RUSAGE_CHILDREN)
        return usage.ru_maxrss  # Already in KB on Linux, bytes on macOS
    except ImportError:
        pass

    # Fallback: try ps command
    try:
        result = subprocess.run(
            ["ps", "-o", "rss=", "-p", str(pid)],
            capture_output=True,
            text=True
        )
        if result.returncode == 0 and result.stdout.strip():
            return int(result.stdout.strip())
    except Exception:
        pass

    return 0


def run_benchmark(benchmark: str, mode: str) -> BenchmarkResult:
    """Run a single benchmark with the specified mode."""
    benchmark_file = BENCHMARK_DIR / f"{benchmark}.astra"

    if not benchmark_file.exists():
        return BenchmarkResult(
            name=benchmark,
            mode=mode,
            time_ms=0,
            error=f"Benchmark not found: {benchmark_file}"
        )

    # Build command based on mode
    if mode == "interpret":
        cmd = [str(ASTRA_BIN), "run", str(benchmark_file), "--interpret"]
    elif mode == "jit":
        cmd = [str(ASTRA_BIN), "run", str(benchmark_file), "--jit"]
    elif mode == "aot":
        # First compile
        compiled_bin = BUILD_DIR / benchmark
        compile_cmd = [str(ASTRA_BIN), "compile", str(benchmark_file), "-o", str(compiled_bin)]

        try:
            compile_result = subprocess.run(
                compile_cmd,
                capture_output=True,
                text=True,
                timeout=60
            )
            if compile_result.returncode != 0:
                return BenchmarkResult(
                    name=benchmark,
                    mode=mode,
                    time_ms=0,
                    error=f"Compilation failed: {compile_result.stderr}"
                )
        except subprocess.TimeoutExpired:
            return BenchmarkResult(
                name=benchmark,
                mode=mode,
                time_ms=0,
                error="Compilation timed out"
            )
        except Exception as e:
            return BenchmarkResult(
                name=benchmark,
                mode=mode,
                time_ms=0,
                error=f"Compilation error: {e}"
            )

        cmd = [str(compiled_bin)]
    else:
        return BenchmarkResult(
            name=benchmark,
            mode=mode,
            time_ms=0,
            error=f"Unknown mode: {mode}"
        )

    # Run benchmark with timing
    try:
        start_time = time.perf_counter()
        result = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=300  # 5 minute timeout
        )
        end_time = time.perf_counter()

        duration_ms = (end_time - start_time) * 1000

        return BenchmarkResult(
            name=benchmark,
            mode=mode,
            time_ms=duration_ms,
            output=result.stdout,
            error=result.stderr if result.returncode != 0 else ""
        )

    except subprocess.TimeoutExpired:
        return BenchmarkResult(
            name=benchmark,
            mode=mode,
            time_ms=0,
            error="Benchmark timed out"
        )
    except Exception as e:
        return BenchmarkResult(
            name=benchmark,
            mode=mode,
            time_ms=0,
            error=str(e)
        )


def run_with_iterations(benchmark: str, mode: str, iterations: int = DEFAULT_ITERATIONS) -> BenchmarkResult:
    """Run benchmark multiple times and return average."""
    times: List[float] = []
    last_result: Optional[BenchmarkResult] = None

    for i in range(iterations):
        result = run_benchmark(benchmark, mode)
        if result.error:
            return result  # Return error immediately
        times.append(result.time_ms)
        last_result = result

    avg_time = statistics.mean(times)

    return BenchmarkResult(
        name=benchmark,
        mode=mode,
        time_ms=avg_time,
        output=last_result.output if last_result else ""
    )


def print_header(mode: str, iterations: int):
    """Print benchmark header."""
    print("=" * 50)
    print("  Astra Benchmark Suite")
    print("=" * 50)
    print(f"\nMode: {mode}")
    print(f"Iterations: {iterations}")
    print(f"Benchmarks: {', '.join(BENCHMARKS)}")
    print(f"Date: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print()


def print_results(results: List[BenchmarkResult], mode: str):
    """Print results for a single mode."""
    mode_names = {
        "interpret": "Interpreter",
        "jit": "JIT",
        "aot": "AOT Compiled"
    }

    print(f"--- {mode_names.get(mode, mode)} Mode ---\n")
    print(f"{'Benchmark':<20} {'Time (ms)':>15}")
    print(f"{'-'*20} {'-'*15}")

    for result in results:
        if result.error:
            print(f"{result.name:<20} {'ERROR':>15}")
            print(f"  {result.error}")
        else:
            print(f"{result.name:<20} {result.time_ms:>12.1f}ms")

    print()


def compare_modes(all_results: Dict[str, List[BenchmarkResult]]):
    """Compare performance across all modes."""
    print("=== Performance Comparison ===\n")
    print(f"{'Benchmark':<20} {'Interpret':>12} {'JIT':>12} {'AOT':>12}")
    print(f"{'-'*20} {'-'*12} {'-'*12} {'-'*12}")

    for benchmark in BENCHMARKS:
        t_interp = next((r.time_ms for r in all_results.get("interpret", [])
                        if r.name == benchmark and not r.error), 0)
        t_jit = next((r.time_ms for r in all_results.get("jit", [])
                     if r.name == benchmark and not r.error), 0)
        t_aot = next((r.time_ms for r in all_results.get("aot", [])
                     if r.name == benchmark and not r.error), 0)

        if t_interp > 0 and t_jit > 0:
            jit_speedup = t_interp / t_jit
            jit_str = f"{t_jit:.1f}ms ({jit_speedup:.2f}x)"
        else:
            jit_str = f"{t_jit:.1f}ms" if t_jit > 0 else "N/A"

        if t_interp > 0 and t_aot > 0:
            aot_speedup = t_interp / t_aot
            aot_str = f"{t_aot:.1f}ms ({aot_speedup:.2f}x)"
        else:
            aot_str = f"{t_aot:.1f}ms" if t_aot > 0 else "N/A"

        interp_str = f"{t_interp:.1f}ms" if t_interp > 0 else "N/A"

        print(f"{benchmark:<20} {interp_str:>12} {jit_str:>12} {aot_str:>12}")

    print()


def save_results(all_results: Dict[str, List[BenchmarkResult]], output_file: str, iterations: int):
    """Save results to file."""
    with open(output_file, "w") as f:
        f.write("Astra Benchmark Results\n")
        f.write("=" * 40 + "\n")
        f.write(f"Date: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}\n")
        f.write(f"Iterations: {iterations}\n\n")

        for mode in ["interpret", "jit", "aot"]:
            f.write(f"\n{mode.upper()} Mode:\n")
            f.write("-" * 30 + "\n")
            for result in all_results.get(mode, []):
                if result.error:
                    f.write(f"  {result.name}: ERROR - {result.error}\n")
                else:
                    f.write(f"  {result.name}: {result.time_ms:.1f}ms\n")

        f.write("\n\nComparison:\n")
        f.write("-" * 30 + "\n")

        for benchmark in BENCHMARKS:
            times = []
            for mode in ["interpret", "jit", "aot"]:
                result = next((r for r in all_results.get(mode, [])
                              if r.name == benchmark and not r.error), None)
                if result:
                    times.append((mode, result.time_ms))

            if times:
                baseline = times[0][1] if times else 1
                parts = [f"{mode}: {t:.1f}ms ({baseline/t:.2f}x)" for mode, t in times]
                f.write(f"  {benchmark}: {', '.join(parts)}\n")

    print(f"Results saved to: {output_file}")


def main():
    parser = argparse.ArgumentParser(description="Astra Benchmark Suite")
    parser.add_argument(
        "--mode",
        choices=["all", "interpret", "jit", "aot"],
        default="all",
        help="Which mode(s) to run"
    )
    parser.add_argument(
        "--iterations",
        type=int,
        default=DEFAULT_ITERATIONS,
        help="Number of iterations per benchmark"
    )
    parser.add_argument(
        "--save",
        action="store_true",
        help="Save results to file"
    )
    args = parser.parse_args()

    iterations = args.iterations

    if not check_astra():
        sys.exit(1)

    print_header(args.mode, iterations)

    all_results: Dict[str, List[BenchmarkResult]] = {}
    modes = ["interpret", "jit", "aot"] if args.mode == "all" else [args.mode]

    for mode in modes:
        results = []
        for benchmark in BENCHMARKS:
            print(f"Running {benchmark} ({mode})...", end=" ", flush=True)
            result = run_with_iterations(benchmark, mode, iterations)
            results.append(result)
            if result.error:
                print(f"ERROR: {result.error}")
            else:
                print(f"{result.time_ms:.1f}ms")

        all_results[mode] = results
        print_results(results, mode)

    if args.mode == "all":
        compare_modes(all_results)

    if args.save or args.mode == "all":
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        output_file = BENCHMARK_DIR / f"results_{timestamp}.txt"
        save_results(all_results, output_file, iterations)

    print("Benchmark complete!")


if __name__ == "__main__":
    main()
