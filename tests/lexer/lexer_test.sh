#!/usr/bin/env bash
#
# Project: Implementace překladače imperativního jazyka IFJ26.
# Varianta: vv-BVS
# Author: Daniel Christopher Vuckan (xvuckad00)
#
# Black-box lexer tests.
# Usage: lexer_test.sh <lexer_driver> [test_name]
#
#   in/<name>.scala   IFJ26 source fed to the driver on stdin
#   out/<name>.out    expected stdout (token stream), compared when expected code is 0
#   out/<name>.code   expected exit code (missing file = 0)

DRIVER="$1"
ONLY="$2"
DIR="$(cd "$(dirname "$0")" && pwd)"
TIMEOUT=5

if [ -z "$DRIVER" ] || [ ! -x "$DRIVER" ]; then
    echo "usage: $0 <lexer_driver> [test_name]" >&2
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
            ok=0; reason="token stream differs"
        fi
    fi

    if [ "$ok" -eq 1 ]; then
        pass=$((pass + 1))
        echo "${GREEN}PASS${RESET} $name"
    else
        failed+=("$name")
        echo "${RED}FAIL${RESET} $name: $reason"
        if [ "$reason" = "token stream differs" ]; then
            sed 's/^/    /' "$WORK/diff"
        elif [ "$exp_code" -eq 0 ] && [ -s "$WORK/act.out" ]; then
            echo "    last tokens:"
            tail -n 5 "$WORK/act.out" | sed 's/^/      /'
        fi
        if [ -s "$WORK/act.err" ]; then
            echo "    stderr:"
            head -n 5 "$WORK/act.err" | sed 's/^/      /'
        fi
    fi
done

echo
if [ "$pass" -eq "$total" ]; then
    echo "${GREEN}lexer: $pass/$total passed${RESET}"
    exit 0
else
    echo "${YELLOW}lexer: $pass/$total passed${RESET}, failed: ${failed[*]}"
    exit 1
fi
