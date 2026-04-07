#!/bin/bash
#
# Astra Benchmark Suite Runner
# Compares interpreter, JIT, and AOT compilation performance
#
# Usage: ./scripts/run_benchmarks.sh [--mode all|interpret|jit|aot]
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
BENCHMARK_DIR="$ROOT_DIR/benchmarks"
BUILD_DIR="$ROOT_DIR/build"
ASTRA="$BUILD_DIR/astra"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
MODE="${1:-all}"
ITERATIONS=3
BENCHMARKS=(
    "game_of_life"
    "fibonacci"
    "json_parse"
    "file_io"
)

# Check if astra binary exists
check_astra() {
    if [[ ! -x "$ASTRA" ]]; then
        echo -e "${RED}Error: Astra binary not found at $ASTRA${NC}"
        echo "Please build Astra first: cd build && cmake .. && make"
        exit 1
    fi
}

# Print header
print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  Astra Benchmark Suite${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""
    echo "Mode: $MODE"
    echo "Iterations: $ITERATIONS"
    echo "Benchmarks: ${BENCHMARKS[*]}"
    echo ""
}

# Run a single benchmark with timing
run_benchmark() {
    local benchmark="$1"
    local mode="$2"
    local file="$BENCHMARK_DIR/${benchmark}.astra"

    if [[ ! -f "$file" ]]; then
        echo -e "${RED}Benchmark not found: $file${NC}"
        return 1
    fi

    local start_time end_time duration
    local output

    case "$mode" in
        "interpret")
            start_time=$(date +%s%N)
            output=$("$ASTRA" run "$file" --interpret 2>&1)
            end_time=$(date +%s%N)
            ;;
        "jit")
            start_time=$(date +%s%N)
            output=$("$ASTRA" run "$file" --jit 2>&1)
            end_time=$(date +%s%N)
            ;;
        "aot")
            local compiled="$BUILD_DIR/${benchmark}"
            start_time=$(date +%s%N)
            "$ASTRA" compile "$file" -o "$compiled" 2>&1
            output=$("$compiled" 2>&1)
            end_time=$(date +%s%N)
            ;;
        *)
            echo -e "${RED}Unknown mode: $mode${NC}"
            return 1
            ;;
    esac

    # Calculate duration in milliseconds
    duration=$(( (end_time - start_time) / 1000000 ))
    echo "$duration"
}

# Run all iterations and calculate average
run_with_iterations() {
    local benchmark="$1"
    local mode="$2"
    local total=0
    local times=()

    for i in $(seq 1 $ITERATIONS); do
        local time_ms=$(run_benchmark "$benchmark" "$mode")
        times+=("$time_ms")
        total=$((total + time_ms))
    done

    local avg=$((total / ITERATIONS))
    echo "$avg"
}

# Get memory usage (platform-specific)
get_memory_usage() {
    local pid="$1"
    if command -v ps &> /dev/null; then
        # macOS/BSD
        ps -o rss= -p "$pid" 2>/dev/null || echo "0"
    else
        echo "0"
    fi
}

# Run benchmark suite for a specific mode
run_suite() {
    local mode="$1"
    local mode_name=""

    case "$mode" in
        "interpret") mode_name="Interpreter" ;;
        "jit") mode_name="JIT" ;;
        "aot") mode_name="AOT Compiled" ;;
    esac

    echo -e "${GREEN}--- $mode_name Mode ---${NC}"
    echo ""
    printf "%-20s %15s\n" "Benchmark" "Time (ms)"
    printf "%-20s %15s\n" "---------" "-------"

    for benchmark in "${BENCHMARKS[@]}"; do
        local avg_time=$(run_with_iterations "$benchmark" "$mode")
        printf "%-20s %15s\n" "$benchmark" "$avg_time"
    done

    echo ""
}

# Compare all modes
compare_modes() {
    echo -e "${YELLOW}=== Performance Comparison ===${NC}"
    echo ""
    printf "%-20s %15s %15s %15s\n" "Benchmark" "Interpret" "JIT" "AOT"
    printf "%-20s %15s %15s %15s\n" "---------" "---------" "---" "---"

    for benchmark in "${BENCHMARKS[@]}"; do
        local t_interp=$(run_with_iterations "$benchmark" "interpret")
        local t_jit=$(run_with_iterations "$benchmark" "jit")
        local t_aot=$(run_with_iterations "$benchmark" "aot")

        # Calculate speedup
        local jit_speedup="1.00x"
        local aot_speedup="1.00x"

        if [[ $t_jit -gt 0 && $t_interp -gt 0 ]]; then
            jit_speedup=$(awk "BEGIN {printf \"%.2f\", $t_interp / $t_jit}")
        fi
        if [[ $t_aot -gt 0 && $t_interp -gt 0 ]]; then
            aot_speedup=$(awk "BEGIN {printf \"%.2f\", $t_interp / $t_aot}")
        fi

        printf "%-20s %12sms %12sms %12sms\n" "$benchmark" "$t_interp" "$t_jit" "$t_aot"
        printf "%-20s %15s %15s\n" "" "(${jit_speedup}x)" "(${aot_speedup}x)"
    done

    echo ""
}

# Save results to file
save_results() {
    local results_file="$ROOT_DIR/benchmarks/results_$(date +%Y%m%d_%H%M%S).txt"

    {
        echo "Astra Benchmark Results"
        echo "========================"
        echo "Date: $(date)"
        echo "Mode: $MODE"
        echo "Iterations: $ITERATIONS"
        echo ""
        run_suite "interpret"
        run_suite "jit"
        run_suite "aot"
        compare_modes
    } | tee "$results_file"

    echo -e "${GREEN}Results saved to: $results_file${NC}"
}

# Main
main() {
    check_astra
    print_header

    case "$MODE" in
        "all")
            run_suite "interpret"
            run_suite "jit"
            run_suite "aot"
            compare_modes
            save_results
            ;;
        "interpret"|"interpret")
            run_suite "interpret"
            ;;
        "jit")
            run_suite "jit"
            ;;
        "aot")
            run_suite "aot"
            ;;
        *)
            echo -e "${RED}Unknown mode: $MODE${NC}"
            echo "Valid modes: all, interpret, jit, aot"
            exit 1
            ;;
    esac

    echo -e "${GREEN}Benchmark complete!${NC}"
}

main "$@"
