#!/usr/bin/env bash
#
# Project: Implementace překladače imperativního jazyka IFJ26.
# Varianta: vv-BVS
# Author: Daniel Christopher Vuckan (xvuckad00)
#
# End-to-end tests: IFJ26 program -> our compiler -> IFJcode26 -> ic26int -> compare stdout.
# Usage: programs_test.sh <compiler> <test_dir> [filter]
#
#   <test_dir> is searched recursively for tests, a test is a group of files:
#   <name>.scala   IFJ26 program, given to the compiler on stdin
#   <name>.in      stdin of the compiled program (missing/empty = no input)
#   <name>.out     expected stdout of the compiled program
#   <name>.rc      optional, expected exit code of the interpreter (default 0)
#
#   Test name = path relative to <test_dir> without .scala (e.g. 09_for/03_to_by).
#   [filter] runs only tests whose name starts with it (09_for, 09_for/03_to_by).
#
# Each test:
#   1. ./compiler < name.scala > <test_dir>/.build/name.ifjcode   compiler has to exit with 0
#   2. ic26int name.ifjcode < name.in                             exit code has to match .rc
#   3. stdout of the interpreter == name.out
#
# Generated code is kept in <test_dir>/.build/ for inspection after the run.
#
# Interpreter is taken from $IC26INT, else <test_dir>/ic26int-linux-x86_64,
# else tests/ic26int-linux-x86_64, else ic26int-linux-x86_64 / ic26int from PATH.
# Without interpreter only step 1 is checked (reported as COMPILED).

COMPILER="$1"
TEST_DIR="$2"
ONLY="$3"
TIMEOUT=5

if [ -z "$COMPILER" ] || [ ! -x "$COMPILER" ] || [ -z "$TEST_DIR" ] || [ ! -d "$TEST_DIR" ]; then
    echo "usage: $0 <compiler> <test_dir> [filter]" >&2
    exit 2
fi
COMPILER="$(cd "$(dirname "$COMPILER")" && pwd)/$(basename "$COMPILER")"
TEST_DIR="$(cd "$TEST_DIR" && pwd)"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD="$TEST_DIR/.build"

# interpreter lookup
INTERP=""
for cand in "$IC26INT" "$TEST_DIR/ic26int-linux-x86_64" "$SCRIPT_DIR/ic26int-linux-x86_64" \
            "$(command -v ic26int-linux-x86_64)" "$(command -v ic26int)"; do
    [ -n "$cand" ] || continue
    if [ -x "$cand" ]; then
        INTERP="$(cd "$(dirname "$cand")" && pwd)/$(basename "$cand")"
        break
    elif [ -f "$cand" ]; then
        echo "interpreter '$cand' is not executable, run: chmod +x $cand" >&2
    fi
done

if [ -t 1 ]; then
    GREEN=$'\e[32m'; RED=$'\e[31m'; YELLOW=$'\e[33m'; RESET=$'\e[0m'
else
    GREEN=""; RED=""; YELLOW=""; RESET=""
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

mapfile -t inputs < <(cd "$TEST_DIR" && find . -path ./.build -prune -o -name '*.scala' -print | sed 's|^\./||; s|\.scala$||' | sort)
if [ -n "$ONLY" ]; then
    ONLY="${ONLY%.scala}"
    filtered=()
    for name in "${inputs[@]}"; do
        [[ "$name" == "$ONLY"* ]] && filtered+=("$name")
    done
    inputs=("${filtered[@]}")
fi
if [ "${#inputs[@]}" -eq 0 ]; then
    echo "no tests found in $TEST_DIR${ONLY:+ matching '$ONLY'}" >&2
    exit 2
fi

if [ -z "$INTERP" ]; then
    echo "${YELLOW}interpreter ic26int not found, only compilation is checked${RESET}"
    echo "(set IC26INT=<path> or put ic26int-linux-x86_64 into $TEST_DIR/)"
    echo
fi

pass=0
compiled=0
total=0
failed=()

for name in "${inputs[@]}"; do
    input="$TEST_DIR/$name.scala"
    stdin_file="$TEST_DIR/$name.in"
    exp_out="$TEST_DIR/$name.out"
    exp_rc=0
    [ -f "$stdin_file" ] || stdin_file=/dev/null
    [ -f "$exp_out" ] || exp_out=/dev/null
    [ -f "$TEST_DIR/$name.rc" ] && exp_rc="$(tr -d '[:space:]' < "$TEST_DIR/$name.rc")"
    code_file="$BUILD/$name.ifjcode"
    mkdir -p "$(dirname "$code_file")"
    total=$((total + 1))

    # 1. compile
    timeout "$TIMEOUT" "$COMPILER" < "$input" > "$code_file" 2> "$WORK/comp.err"
    code=$?
    if [ "$code" -ne 0 ]; then
        failed+=("$name")
        if [ "$code" -eq 124 ]; then
            echo "${RED}FAIL${RESET} $name: compiler timeout after ${TIMEOUT}s"
        else
            echo "${RED}FAIL${RESET} $name: compiler exit code $code (expected 0)"
        fi
        if [ -s "$WORK/comp.err" ]; then
            head -n 5 "$WORK/comp.err" | sed 's/^/      /'
        fi
        continue
    fi

    if [ ! -s "$code_file" ]; then
        failed+=("$name")
        echo "${RED}FAIL${RESET} $name: compiler produced no code"
        continue
    fi

    if [ -z "$INTERP" ]; then
        compiled=$((compiled + 1))
        echo "${YELLOW}COMPILED${RESET} $name (output not checked, no interpreter)"
        continue
    fi

    # 2. interpret
    timeout "$TIMEOUT" "$INTERP" "$code_file" < "$stdin_file" > "$WORK/act.out" 2> "$WORK/int.err"
    code=$?
    if [ "$code" -ne "$exp_rc" ]; then
        failed+=("$name")
        if [ "$code" -eq 124 ]; then
            echo "${RED}FAIL${RESET} $name: interpreter timeout after ${TIMEOUT}s (infinite loop?)"
        else
            echo "${RED}FAIL${RESET} $name: interpreter exit code $code (expected $exp_rc)"
        fi
        if [ -s "$WORK/int.err" ]; then
            head -n 5 "$WORK/int.err" | sed 's/^/      /'
        fi
        echo "      generated code: ${code_file#"$PWD"/}"
        continue
    fi

    # 3. compare output
    if diff -u --label expected --label actual "$exp_out" "$WORK/act.out" > "$WORK/diff"; then
        pass=$((pass + 1))
        echo "${GREEN}PASS${RESET} $name"
    else
        failed+=("$name")
        echo "${RED}FAIL${RESET} $name: output differs"
        sed 's/^/      /' "$WORK/diff" | head -n 30
        echo "      generated code: ${code_file#"$PWD"/}"
    fi
done

label="$(basename "$TEST_DIR")"
echo
if [ "${#failed[@]}" -ne 0 ]; then
    if [ "${#failed[@]}" -le 15 ]; then
        echo "${YELLOW}$label: $pass/$total passed${RESET}, failed: ${failed[*]}"
    else
        # too many names to list, show failures per category (subdirectory)
        echo "${YELLOW}$label: $pass/$total passed${RESET}, failed per category:"
        printf '%s\n' "${failed[@]}" | awk -F/ '{print (NF > 1 ? $1 : ".")}' | uniq -c | \
            awk '{printf "      %-20s %d\n", $2, $1}'
    fi
    exit 1
elif [ -z "$INTERP" ]; then
    echo "${YELLOW}$label: $compiled/$total compiled, output not checked (no interpreter)${RESET}"
    exit 0
else
    echo "${GREEN}$label: $pass/$total passed${RESET}"
    exit 0
fi
