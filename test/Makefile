# Testy tabulky symbolov - spustaj z tohto priecinka (tests/)
#
#   make            - prelozi vsetky testy
#   make test       - prelozi a spusti vsetky testy (najprv po moduloch, potom dokopy)
#   make run_tree   - prelozi a spusti iba test stromu (rovnako run_type, run_stack, run_table, run_all)
#   make clean
#
# Kazdy test sa linkuje IBA s modulmi, ktore potrebuje.

CC      = gcc
SRC     = ..
CFLAGS  = -std=c11 -Wall -Wextra -g -fsanitize=address,undefined -I$(SRC)

TYPE_SRC  = $(SRC)/sym_type.c
TREE_SRC  = $(TYPE_SRC) $(SRC)/sym_tree.c
STACK_SRC = $(TREE_SRC) $(SRC)/sym_stack.c
TABLE_SRC = $(STACK_SRC) $(SRC)/sym_table.c

HDRS  = $(wildcard $(SRC)/sym_*.h) test_utils.h tree_helpers.h
TESTS = test_type test_tree test_stack test_table test_all

all: $(TESTS)

test_type: test_type.c $(TYPE_SRC) $(HDRS)
	$(CC) $(CFLAGS) -o $@ test_type.c $(TYPE_SRC)

test_tree: test_tree.c $(TREE_SRC) $(HDRS)
	$(CC) $(CFLAGS) -o $@ test_tree.c $(TREE_SRC)

test_stack: test_stack.c $(STACK_SRC) $(HDRS)
	$(CC) $(CFLAGS) -o $@ test_stack.c $(STACK_SRC)

test_table: test_table.c $(TABLE_SRC) $(HDRS)
	$(CC) $(CFLAGS) -o $@ test_table.c $(TABLE_SRC)

test_all: test_all.c $(TABLE_SRC) $(HDRS)
	$(CC) $(CFLAGS) -o $@ test_all.c $(TABLE_SRC)

test: all
	@for t in $(TESTS); do ./$$t || exit 1; done
	@echo "Vsetky testy presli."

run_%: test_%
	./$<

clean:
	rm -f $(TESTS)

.PHONY: all test clean
