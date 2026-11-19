#!/usr/bin/env bash
#
# Project: Implementace překladače imperativního jazyka IFJ26.
# Varianta: vv-BVS
# Author: Daniel Christopher Vuckan (xvuckad00)
#
# Black-box semantic tests (typed AST output).
# Usage: semantic_test.sh <semantic_driver> [test_name]
#
#   in/<name>.scala   IFJ26 source fed to the driver on stdin
#   out/<name>.out    expected stdout (typed AST), compared when expected code is 0
#   out/<name>.code   expected exit code (missing file = 0)

DRIVER="$1"
ONLY="$2"
DIR="$(cd "$(dirname "$0")" && pwd)"
TIMEOUT=5

if [ -z "$DRIVER" ] || [ ! -x "$DRIVER" ]; then
    echo "usage: $0 <semantic_driver> [test_name]" >&2
    exit 2
fi
DRIVER="$(cd "$(dirname "$DRIVER")" && pwd)/$(basename "$DRIVER")"

if [ -t 1 ]; then
    GREEN=$'\e[32m'; RED=$'\e[31m'; YELLOW=$'\e[33m'; RESET=$'\e[0m'
else
    GREEN=""; RED=""; YELLOW=""; RESET=""
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

pass=0
total=0
failed=()

if [ -n "$ONLY" ]; then
    inputs=("$DIR/in/$ONLY.scala")
    if [ ! -f "${inputs[0]}" ]; then
        echo "test '$ONLY' not found ($DIR/in/$ONLY.scala)" >&2
        exit 2
    fi
else
    inputs=("$DIR"/in/*.scala)
fi

for input in "${inputs[@]}"; do
    name="$(basename "$input" .scala)"
    exp_out="$DIR/out/$name.out"
    exp_code_file="$DIR/out/$name.code"
    exp_code=0
    [ -f "$exp_code_file" ] && exp_code="$(tr -d '[:space:]' < "$exp_code_file")"

    total=$((total + 1))

    timeout "$TIMEOUT" "$DRIVER" < "$input" > "$WORK/act.out" 2> "$WORK/act.err"
    code=$?

    ok=1
    reason=""
    if [ "$code" -eq 124 ]; then
        ok=0; reason="timeout after ${TIMEOUT}s (infinite loop?)"
    elif [ "$code" -ne "$exp_code" ]; then
        ok=0; reason="exit code: expected $exp_code, got $code"
    elif [ "$exp_code" -eq 0 ]; then
        if [ ! -f "$exp_out" ]; then
            ok=0; reason="missing expected output $exp_out"
        elif ! diff -u --label expected --label actual "$exp_out" "$WORK/act.out" > "$WORK/diff"; then
            ok=0; reason="typed AST differs"
        fi
    fi

    if [ "$ok" -eq 1 ]; then
        pass=$((pass + 1))
        echo "${GREEN}PASS${RESET} $name"
    else
        failed+=("$name")
        echo "${RED}FAIL${RESET} $name: $reason"

        # expected: typed AST from out/<name>.out, or only the error exit code
        echo "    ${GREEN}expected${RESET} (exit code $exp_code):"
        if [ "$exp_code" -eq 0 ] && [ -f "$exp_out" ]; then
            sed 's/^/      /' "$exp_out"
        elif [ "$exp_code" -ne 0 ]; then
            echo "      (error, no typed AST)"
        fi

        # got: typed AST printed by the driver, error message
        echo "    ${RED}got${RESET} (exit code $code):"
        if [ -s "$WORK/act.out" ]; then
            sed 's/^/      /' "$WORK/act.out"
        else
            echo "      (no typed AST printed)"
        fi
        if [ -s "$WORK/act.err" ]; then
            echo "      stderr:"
            head -n 5 "$WORK/act.err" | sed 's/^/        /'
        fi
        # line by line difference of the AST trees
        if [ "$reason" = "typed AST differs" ]; then
            echo "    diff:"
            sed 's/^/      /' "$WORK/diff"
        fi
    fi
done

echo
if [ "$pass" -eq "$total" ]; then
    echo "${GREEN}semantic: $pass/$total passed${RESET}"
    exit 0
else
    echo "${YELLOW}semantic: $pass/$total passed${RESET}, failed: ${failed[*]}"
    exit 1
fi
