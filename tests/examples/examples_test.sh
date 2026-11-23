#!/usr/bin/env bash
#
# Project: Implementace překladače imperativního jazyka IFJ26.
# Varianta: vv-BVS
# Author: Daniel Christopher Vuckan (xvuckad00)
#
# End-to-end tests on the official IFJ26 examples (IFJ26_examples from e-learning).
# Usage: examples_test.sh <compiler> [test_name]
#
#   <name>.scala   IFJ26 program, given to the compiler on stdin
#   <name>.in      stdin of the compiled program (empty = no input)
#   <name>.out     expected stdout of the compiled program
#
# Each test:
#   1. ./compiler < name.scala > name.ifjcode     compiler has to exit with 0
#   2. ic26int name.ifjcode < name.in             interpreter has to exit with 0
#   3. stdout of the interpreter == name.out
#
# Interpreter is taken from $IC26INT, else tests/examples/ic26int-linux-x86_64,
# else tests/ic26int-linux-x86_64, else ic26int-linux-x86_64 / ic26int from PATH.
# Without interpreter only step 1 is checked (reported as COMPILED).

COMPILER="$1"
ONLY="$2"
DIR="$(cd "$(dirname "$0")" && pwd)"
TIMEOUT=5

if [ -z "$COMPILER" ] || [ ! -x "$COMPILER" ]; then
    echo "usage: $0 <compiler> [test_name]" >&2
    exit 2
fi
COMPILER="$(cd "$(dirname "$COMPILER")" && pwd)/$(basename "$COMPILER")"

# interpreter lookup
INTERP=""
for cand in "$IC26INT" "$DIR/ic26int-linux-x86_64" "$DIR/../ic26int-linux-x86_64" \
            "$(command -v ic26int-linux-x86_64)" "$(command -v ic26int)"; do
    if [ -n "$cand" ] && [ -x "$cand" ]; then
        INTERP="$cand"
        break
    fi
done

if [ -t 1 ]; then
    GREEN=$'\e[32m'; RED=$'\e[31m'; YELLOW=$'\e[33m'; RESET=$'\e[0m'
else
    GREEN=""; RED=""; YELLOW=""; RESET=""
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

if [ -n "$ONLY" ]; then
    inputs=("$DIR/$ONLY.scala")
    if [ ! -f "${inputs[0]}" ]; then
        echo "test '$ONLY' not found ($DIR/$ONLY.scala)" >&2
        exit 2
    fi
else
    inputs=("$DIR"/*.scala)
fi

if [ -z "$INTERP" ]; then
    echo "${YELLOW}interpreter ic26int not found, only compilation is checked${RESET}"
    echo "(set IC26INT=<path> or put ic26int-linux-x86_64 into tests/examples/)"
    echo
fi

pass=0
compiled=0
total=0
failed=()

for input in "${inputs[@]}"; do
    name="$(basename "$input" .scala)"
    stdin_file="$DIR/$name.in"
    exp_out="$DIR/$name.out"
    [ -f "$stdin_file" ] || stdin_file=/dev/null
    total=$((total + 1))

    # 1. compile
    timeout "$TIMEOUT" "$COMPILER" < "$input" > "$WORK/$name.ifjcode" 2> "$WORK/comp.err"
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

    if [ -z "$INTERP" ]; then
        compiled=$((compiled + 1))
        echo "${YELLOW}COMPILED${RESET} $name (output not checked, no interpreter)"
        continue
    fi

    # 2. interpret
    timeout "$TIMEOUT" "$INTERP" "$WORK/$name.ifjcode" < "$stdin_file" > "$WORK/act.out" 2> "$WORK/int.err"
    code=$?
    if [ "$code" -ne 0 ]; then
        failed+=("$name")
        if [ "$code" -eq 124 ]; then
            echo "${RED}FAIL${RESET} $name: interpreter timeout after ${TIMEOUT}s (infinite loop?)"
        else
            echo "${RED}FAIL${RESET} $name: interpreter exit code $code (expected 0)"
        fi
        if [ -s "$WORK/int.err" ]; then
            head -n 5 "$WORK/int.err" | sed 's/^/      /'
        fi
        echo "      generated code: first lines"
        head -n 10 "$WORK/$name.ifjcode" | sed 's/^/        /'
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
    fi
done

echo
if [ "${#failed[@]}" -ne 0 ]; then
    echo "${YELLOW}examples: $pass/$total passed${RESET}, failed: ${failed[*]}"
    exit 1
elif [ -z "$INTERP" ]; then
    echo "${YELLOW}examples: $compiled/$total compiled, output not checked (no interpreter)${RESET}"
    exit 0
else
    echo "${GREEN}examples: $pass/$total passed${RESET}"
    exit 0
fi
