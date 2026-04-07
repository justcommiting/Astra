#!/bin/bash
# test_examples.sh - Supervised test harness for Astra examples and benchmarks.

set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ASTRA_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
WORKSPACE_ROOT="$(cd "${ASTRA_DIR}/.." && pwd)"
EXAMPLES_DIR="${ASTRA_DIR}/examples"
BENCHMARKS_DIR="${ASTRA_DIR}/benchmarks"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

TOTAL=0
PASSED=0
FAILED=0
SKIPPED=0
SYNTAX_ONLY=0
WARNED=0

INTERPRET_MODE=false
VERBOSE=false
SYNTAX_CHECK=false
DEBUG_ON_FAILURE=false
DEBUG_LEVEL="verbose"
TIMEOUT_SECONDS=20
MEMORY_LIMIT_MB=1024
FILTER="*.astra"

declare -a PASS_FILES=()
declare -a WARN_FILES=()
declare -a FAIL_FILES=()
declare -a SYNTAX_FAIL_FILES=()
declare -a SEGFAULT_FILES=()
declare -a STRING_EXCEPT_FILES=()
declare -a USER_ERROR_FILES=()
declare -a TIMEOUT_FILES=()
declare -a MEMORY_LIMIT_FILES=()
declare -a DEBUG_LOG_FILES=()

print_help() {
    cat <<EOF
Usage: $0 [options]

Test all Astra example files with process supervision.

Options:
  --interpret               Force interpreter mode
  --syntax-only             Check syntax only with --tokens
  --verbose, -v             Show output excerpts for each test
  --timeout <seconds>       Kill a test if it runs too long (default: ${TIMEOUT_SECONDS})
  --memory-limit-mb <mb>    Kill a test if RSS exceeds this limit (default: ${MEMORY_LIMIT_MB})
  --debug-on-failure        Re-run failing or warning cases with --debug
  --debug-level <level>     Debug level for reruns or debug runs (default: ${DEBUG_LEVEL})
  --filter <glob>           Limit files, for example '*life*.astra'
  --help, -h                Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --interpret)
            INTERPRET_MODE=true
            shift
            ;;
        --syntax-only)
            SYNTAX_CHECK=true
            shift
            ;;
        --verbose|-v)
            VERBOSE=true
            shift
            ;;
        --timeout)
            TIMEOUT_SECONDS="$2"
            shift 2
            ;;
        --memory-limit-mb)
            MEMORY_LIMIT_MB="$2"
            shift 2
            ;;
        --debug-on-failure)
            DEBUG_ON_FAILURE=true
            shift
            ;;
        --debug-level)
            DEBUG_LEVEL="$2"
            shift 2
            ;;
        --filter)
            FILTER="$2"
            shift 2
            ;;
        --help|-h)
            print_help
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            print_help
            exit 1
            ;;
    esac
done

resolve_astra_binary() {
    if [[ -n "${ASTRA_BINARY:-}" && -x "${ASTRA_BINARY}" ]]; then
        echo "${ASTRA_BINARY}"
        return
    fi

    local candidates=(
        "${WORKSPACE_ROOT}/build/astra"
        "${ASTRA_DIR}/build/astra"
    )
    local candidate
    for candidate in "${candidates[@]}"; do
        if [[ -x "${candidate}" ]]; then
            echo "${candidate}"
            return
        fi
    done

    return 1
}

ASTRA="$(resolve_astra_binary)" || {
    echo -e "${RED}Error: could not find a built Astra binary${NC}"
    echo "Checked: ${WORKSPACE_ROOT}/build/astra and ${ASTRA_DIR}/build/astra"
    exit 1
}

TMP_DIR="$(mktemp -d)"
cleanup() {
    rm -rf "${TMP_DIR}"
}
trap cleanup EXIT

trim_output() {
    local file="$1"
    if [[ ! -s "${file}" ]]; then
        return
    fi
    head -n 8 "${file}" | sed 's/^/       /'
}

stdin_payload_for_file() {
    local filename="$1"
    case "${filename}" in
        input_demo.astra)
            printf 'Astra\nHarness\n37\n'
            ;;
    esac
}

append_example_args() {
    local filename="$1"
    case "${filename}" in
        args_demo.astra)
            RUN_ARGS+=("sample-input.txt" "output-dir" "--verbose")
            ;;
        cli_example.astra)
            RUN_ARGS+=("--name" "Harness" "--count" "2")
            ;;
    esac
}

run_command_with_limits() {
    local stdout_file="$1"
    local stderr_file="$2"
    local stdin_payload="$3"
    shift 3

    local stdin_file="${TMP_DIR}/stdin_payload.$$.$RANDOM.txt"
    local state_file="${TMP_DIR}/run_state.$$.$RANDOM.txt"

    printf '%s' "${stdin_payload}" >"${stdin_file}"

    python3 - "$stdout_file" "$stderr_file" "$state_file" "$TIMEOUT_SECONDS" "$MEMORY_LIMIT_MB" "$stdin_file" "$@" <<'PY'
import os
import signal
import subprocess
import sys
import time

stdout_file, stderr_file, state_file, timeout_s, memory_limit_mb, stdin_file, *cmd = sys.argv[1:]
timeout_s = int(timeout_s)
memory_limit_kb = int(memory_limit_mb) * 1024
peak_rss_kb = 0
status = "ok"
exit_code = 0

def rss_kb(pid):
    try:
        output = subprocess.check_output(["ps", "-o", "rss=", "-p", str(pid)], text=True)
    except subprocess.CalledProcessError:
        return 0
    output = output.strip()
    if not output:
        return 0
    try:
        return int(output.split()[0])
    except ValueError:
        return 0

def kill_process_group(pid):
    for sig in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.killpg(pid, sig)
        except PermissionError:
            try:
                os.kill(pid, sig)
            except ProcessLookupError:
                return
            except PermissionError:
                return
        except ProcessLookupError:
            return
        time.sleep(0.3)

try:
    with open(stdout_file, "wb") as out, open(stderr_file, "wb") as err:
        stdin_handle = open(stdin_file, "rb") if os.path.getsize(stdin_file) > 0 else subprocess.DEVNULL
        try:
            proc = subprocess.Popen(cmd, stdin=stdin_handle, stdout=out, stderr=err, start_new_session=True)
            started = time.time()

            while True:
                current_rss = rss_kb(proc.pid)
                if current_rss > peak_rss_kb:
                    peak_rss_kb = current_rss

                if proc.poll() is not None:
                    break

                if current_rss > memory_limit_kb:
                    status = "memory"
                    kill_process_group(proc.pid)
                    break

                if time.time() - started >= timeout_s:
                    status = "timeout"
                    kill_process_group(proc.pid)
                    break

                time.sleep(0.2)

            exit_code = proc.wait()
        finally:
            if stdin_handle is not subprocess.DEVNULL:
                stdin_handle.close()
except Exception as exc:
    status = "crash"
    exit_code = 1
    with open(stderr_file, "ab") as err:
        err.write((f"\n[monitor error] {exc}\n").encode("utf-8"))

if status == "ok" and exit_code == 139:
    status = "segfault"
elif status == "ok" and exit_code in (134, 136):
    status = "crash"

with open(state_file, "w", encoding="utf-8") as handle:
    handle.write(f"LAST_RUN_EXIT_CODE={exit_code}\n")
    handle.write(f"LAST_RUN_STATUS={status}\n")
    handle.write(f"LAST_RUN_PEAK_RSS_KB={peak_rss_kb}\n")
PY

    LAST_RUN_EXIT_CODE=0
    LAST_RUN_STATUS="crash"
    LAST_RUN_PEAK_RSS_KB=0
    while IFS='=' read -r key value; do
        case "${key}" in
            LAST_RUN_EXIT_CODE)
                LAST_RUN_EXIT_CODE="${value}"
                ;;
            LAST_RUN_STATUS)
                LAST_RUN_STATUS="${value}"
                ;;
            LAST_RUN_PEAK_RSS_KB)
                LAST_RUN_PEAK_RSS_KB="${value}"
                ;;
        esac
    done <"${state_file}"

    rm -f "${stdin_file}" "${state_file}"
}

run_debug_capture() {
    local file="$1"
    local label="$2"
    local stdin_payload="$3"
    shift 3

    local debug_file="${TMP_DIR}/${label}.debug.log"
    local debug_stdout="${TMP_DIR}/${label}.debug.stdout.log"
    local debug_stderr="${TMP_DIR}/${label}.debug.stderr.log"
    local debug_args=("$@" "--debug=${DEBUG_LEVEL}")

    run_command_with_limits "${debug_stdout}" "${debug_stderr}" "${stdin_payload}" "${debug_args[@]}"
    cat "${debug_stdout}" "${debug_stderr}" >"${debug_file}"

    DEBUG_LOG_FILES+=("${label} -> ${debug_file}")
    if $VERBOSE; then
        echo "       Debug excerpt:"
        trim_output "${debug_file}"
    fi
}

classify_output() {
    local output_file="$1"
    local sanitized_output

    sanitized_output="$(perl -pe 's/\e\[[0-9;]*m//g' "${output_file}")"

    if grep -q "Lexer error" <<<"${sanitized_output}"; then
        echo "lexer"
        return
    fi

    if grep -q "Parse error" <<<"${sanitized_output}"; then
        echo "parse"
        return
    fi

    if grep -q "basic_string" <<<"${sanitized_output}"; then
        echo "basic_string"
        return
    fi

    if grep -q "^error " <<<"${sanitized_output}"; then
        if grep -q "Cannot assign to immutable" <<<"${sanitized_output}"; then
            echo "user_error"
        else
            echo "runtime_warning"
        fi
        return
    fi

    echo "success"
}

run_test() {
    local file="$1"
    local category="$2"
    local filename
    local label
    local syntax_file
    local syntax_stdout_file
    local syntax_stderr_file
    local stdout_file
    local stderr_file
    local combined_file
    local syntax_class
    local run_class
    local stdin_payload
    local peak_mb

    filename="$(basename "${file}")"
    label="${category}/${filename}"
    syntax_file="${TMP_DIR}/${category}_${filename}.syntax.log"
    syntax_stdout_file="${TMP_DIR}/${category}_${filename}.syntax.stdout.log"
    syntax_stderr_file="${TMP_DIR}/${category}_${filename}.syntax.stderr.log"
    stdout_file="${TMP_DIR}/${category}_${filename}.stdout.log"
    stderr_file="${TMP_DIR}/${category}_${filename}.stderr.log"
    combined_file="${TMP_DIR}/${category}_${filename}.combined.log"

    TOTAL=$((TOTAL + 1))

    if [[ ! -f "${file}" ]]; then
        echo -e "${YELLOW}[SKIP]${NC} ${label} - File not found"
        SKIPPED=$((SKIPPED + 1))
        return
    fi

    run_command_with_limits "${syntax_stdout_file}" "${syntax_stderr_file}" "" "${ASTRA}" run "${file}" --tokens
    cat "${syntax_stdout_file}" "${syntax_stderr_file}" >"${syntax_file}"

    case "${LAST_RUN_STATUS}" in
        memory)
            echo -e "${RED}[FAIL]${NC} ${label} - syntax check exceeded memory limit"
            MEMORY_LIMIT_FILES+=("${label} (syntax)")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${syntax_file}"
            fi
            return
            ;;
        timeout)
            echo -e "${RED}[FAIL]${NC} ${label} - syntax check timed out after ${TIMEOUT_SECONDS}s"
            TIMEOUT_FILES+=("${label} (syntax)")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${syntax_file}"
            fi
            return
            ;;
        segfault)
            echo -e "${RED}[FAIL]${NC} ${label} - syntax check segfaulted"
            SEGFAULT_FILES+=("${label} (syntax)")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${syntax_file}"
            fi
            return
            ;;
        crash)
            echo -e "${RED}[FAIL]${NC} ${label} - syntax check crashed (exit ${LAST_RUN_EXIT_CODE})"
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${syntax_file}"
            fi
            return
            ;;
    esac

    syntax_class="$(classify_output "${syntax_file}")"

    if [[ "${syntax_class}" == "lexer" || "${syntax_class}" == "parse" ]]; then
        echo -e "${RED}[FAIL]${NC} ${label} - ${syntax_class} error"
        SYNTAX_FAIL_FILES+=("${label}")
        FAIL_FILES+=("${label}")
        FAILED=$((FAILED + 1))
        if $VERBOSE; then
            trim_output "${syntax_file}"
        fi
        return
    fi

    if $SYNTAX_CHECK; then
        echo -e "${GREEN}[PASS]${NC} ${label} (syntax OK)"
        PASS_FILES+=("${label}")
        PASSED=$((PASSED + 1))
        SYNTAX_ONLY=$((SYNTAX_ONLY + 1))
        return
    fi

    RUN_ARGS=("${ASTRA}" run "${file}")
    if $INTERPRET_MODE; then
        RUN_ARGS+=("--interpret")
    fi
    append_example_args "${filename}"
    stdin_payload="$(stdin_payload_for_file "${filename}")"

    run_command_with_limits "${stdout_file}" "${stderr_file}" "${stdin_payload}" "${RUN_ARGS[@]}"
    cat "${stdout_file}" "${stderr_file}" >"${combined_file}"
    peak_mb=$(( (LAST_RUN_PEAK_RSS_KB + 1023) / 1024 ))

    case "${LAST_RUN_STATUS}" in
        memory)
            echo -e "${RED}[FAIL]${NC} ${label} - memory limit exceeded (${peak_mb} MB > ${MEMORY_LIMIT_MB} MB)"
            MEMORY_LIMIT_FILES+=("${label}")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_memory" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            return
            ;;
        timeout)
            echo -e "${RED}[FAIL]${NC} ${label} - timeout after ${TIMEOUT_SECONDS}s"
            TIMEOUT_FILES+=("${label}")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_timeout" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            return
            ;;
        segfault)
            echo -e "${RED}[FAIL]${NC} ${label} - segmentation fault"
            SEGFAULT_FILES+=("${label}")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_segfault" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            return
            ;;
        crash)
            echo -e "${RED}[FAIL]${NC} ${label} - process crash (exit ${LAST_RUN_EXIT_CODE})"
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_crash" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            return
            ;;
    esac

    run_class="$(classify_output "${combined_file}")"

    case "${run_class}" in
        basic_string)
            echo -e "${RED}[FAIL]${NC} ${label} - C++ string exception"
            STRING_EXCEPT_FILES+=("${label}")
            FAIL_FILES+=("${label}")
            FAILED=$((FAILED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_string" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            ;;
        user_error)
            echo -e "${YELLOW}[WARN]${NC} ${label} - expected user/runtime diagnostic (${peak_mb} MB peak)"
            USER_ERROR_FILES+=("${label}")
            WARN_FILES+=("${label}")
            WARNED=$((WARNED + 1))
            PASSED=$((PASSED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_warn" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            ;;
        runtime_warning)
            echo -e "${YELLOW}[WARN]${NC} ${label} - runtime/semantic diagnostic (${peak_mb} MB peak)"
            USER_ERROR_FILES+=("${label}")
            WARN_FILES+=("${label}")
            WARNED=$((WARNED + 1))
            PASSED=$((PASSED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            if $DEBUG_ON_FAILURE; then
                run_debug_capture "${file}" "${category}_${filename}_warn" "${stdin_payload}" "${RUN_ARGS[@]}"
            fi
            ;;
        *)
            echo -e "${GREEN}[PASS]${NC} ${label} (${peak_mb} MB peak)"
            PASS_FILES+=("${label}")
            PASSED=$((PASSED + 1))
            if $VERBOSE; then
                trim_output "${combined_file}"
            fi
            ;;
    esac
}

run_directory() {
    local dir="$1"
    local category="$2"
    local found=false
    local file

    if [[ ! -d "${dir}" ]]; then
        return
    fi

    echo
    echo "Testing ${category}/..."
    echo "----------------------------------------"

    for file in "${dir}"/${FILTER}; do
        if [[ -f "${file}" ]]; then
            found=true
            run_test "${file}" "${category}"
        fi
    done

    if [[ "${found}" == false ]]; then
        echo -e "${YELLOW}[SKIP]${NC} ${category}/ - no files matched ${FILTER}"
    fi
}

echo "========================================"
echo "Astra Example Files Test Harness"
echo "========================================"
echo
echo "Compiler: ${ASTRA}"
if $SYNTAX_CHECK; then
    echo "Mode: Syntax check only"
elif $INTERPRET_MODE; then
    echo "Mode: Interpreter"
else
    echo "Mode: JIT"
fi
echo "Timeout: ${TIMEOUT_SECONDS}s"
echo "Memory limit: ${MEMORY_LIMIT_MB} MB RSS"
echo "Filter: ${FILTER}"
if $DEBUG_ON_FAILURE; then
    echo "Debug reruns: enabled (${DEBUG_LEVEL})"
fi
echo

run_directory "${EXAMPLES_DIR}" "examples"
run_directory "${BENCHMARKS_DIR}" "benchmarks"

echo
echo "Testing root-level .astra files..."
echo "----------------------------------------"
ROOT_FOUND=false
for file in "${ASTRA_DIR}"/${FILTER}; do
    if [[ -f "${file}" ]]; then
        ROOT_FOUND=true
        run_test "${file}" "root"
    fi
done
if [[ "${ROOT_FOUND}" == false ]]; then
    echo -e "${YELLOW}[SKIP]${NC} root/ - no files matched ${FILTER}"
fi

echo
echo "========================================"
echo "Test Summary"
echo "========================================"
echo -e "Total:       ${TOTAL}"
echo -e "${GREEN}Passed:      ${PASSED}${NC}"
echo -e "${YELLOW}Warnings:    ${WARNED}${NC}"
echo -e "${RED}Failed:      ${FAILED}${NC}"
echo -e "${YELLOW}Skipped:     ${SKIPPED}${NC}"
if [[ ${SYNTAX_ONLY} -gt 0 ]]; then
    echo -e "${CYAN}Syntax-only: ${SYNTAX_ONLY}${NC}"
fi
echo

if [[ ${#SYNTAX_FAIL_FILES[@]} -gt 0 ]]; then
    echo -e "${RED}--- Syntax Errors ---${NC}"
    printf '  - %s\n' "${SYNTAX_FAIL_FILES[@]}"
    echo
fi

if [[ ${#TIMEOUT_FILES[@]} -gt 0 ]]; then
    echo -e "${RED}--- Timeouts ---${NC}"
    printf '  - %s\n' "${TIMEOUT_FILES[@]}"
    echo
fi

if [[ ${#MEMORY_LIMIT_FILES[@]} -gt 0 ]]; then
    echo -e "${RED}--- Memory Limit Exceeded ---${NC}"
    printf '  - %s\n' "${MEMORY_LIMIT_FILES[@]}"
    echo
fi

if [[ ${#SEGFAULT_FILES[@]} -gt 0 ]]; then
    echo -e "${RED}--- Segmentation Faults ---${NC}"
    printf '  - %s\n' "${SEGFAULT_FILES[@]}"
    echo
fi

if [[ ${#STRING_EXCEPT_FILES[@]} -gt 0 ]]; then
    echo -e "${RED}--- C++ String Exceptions ---${NC}"
    printf '  - %s\n' "${STRING_EXCEPT_FILES[@]}"
    echo
fi

if [[ ${#USER_ERROR_FILES[@]} -gt 0 ]]; then
    echo -e "${YELLOW}--- Runtime Diagnostics Observed ---${NC}"
    printf '  - %s\n' "${USER_ERROR_FILES[@]}"
    echo
fi

if [[ ${#DEBUG_LOG_FILES[@]} -gt 0 ]]; then
    echo -e "${CYAN}--- Debug Captures ---${NC}"
    printf '  - %s\n' "${DEBUG_LOG_FILES[@]}"
    echo
fi

if [[ ${FAILED} -gt 0 ]]; then
    echo -e "${RED}Some tests failed.${NC}"
    exit 1
fi

echo -e "${GREEN}Harness completed successfully.${NC}"
exit 0
