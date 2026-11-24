#Project: Implementace překladače imperativního jazyka IFJ26.
#Varianta: vv-BVS
#Author: Daniel Christopher Vuckan (xvuckad00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g

TARGET = src/ifj26
OBJS = $(patsubst %.c,%.o,$(wildcard src/*.c))
INPUT = tests/ifj26/template.txt
SUITE = $(filter parser lexer semantic examples code,$(MAKECMDGOALS))
IC26INT ?= ../ic26int-linux-x86_64
export IC26INT
LEXER_DRIVER = tests/lexer/lexer_driver
PARSER_DRIVER = tests/parser/parser_driver
SEMANTIC_DRIVER = tests/semantic/semantic_driver

ZIP = xvuckad00.zip

.PHONY: build all run full test parser lexer semantic examples code trace clean final

build: $(TARGET)

all: build

run: $(TARGET)
	./$(TARGET) < $(INPUT)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

src/%.o: src/%.c src/*.h
	$(CC) $(CFLAGS) -c $< -o $@

#black-box lexer test driver (links only the lexer module and its indentation stack)
$(LEXER_DRIVER): tests/lexer/lexer_driver.c src/lexer.o src/lexer.h
	$(CC) $(CFLAGS) -Isrc tests/lexer/lexer_driver.c src/lexer.o -o $@

#black-box parser test driver (parser.c without its main + all other modules)
tests/parser/parser.o: src/parser.c src/*.h
	$(CC) $(CFLAGS) -Dmain=ifj26_main -c $< -o $@

$(PARSER_DRIVER): tests/parser/parser_driver.c src/parser.c src/*.h $(filter-out src/parser.o,$(OBJS))
	$(CC) $(CFLAGS) -Isrc tests/parser/parser_driver.c $(filter-out src/parser.o,$(OBJS)) -o $@

#black-box semantic test driver (parser.c without its main + all other modules, prints typed AST)
$(SEMANTIC_DRIVER): tests/semantic/semantic_driver.c src/parser.c src/*.h $(filter-out src/parser.o,$(OBJS))
	$(CC) $(CFLAGS) -Isrc tests/semantic/semantic_driver.c $(filter-out src/parser.o,$(OBJS)) -o $@

#make test | make test lexer|parser|semantic|examples|code [T=<test_name>]
#examples: compiles official examples, runs them in ic26int (IC26INT=<path>) and compares output
#code: small per-statement programs for codegen (tests/code/<category>/), T=<category>[/<test>]
test: $(if $(filter lexer,$(SUITE)),$(LEXER_DRIVER),$(if $(filter parser,$(SUITE)),$(PARSER_DRIVER),$(if $(filter semantic,$(SUITE)),$(SEMANTIC_DRIVER),$(TARGET))))
ifeq ($(SUITE),)
	bash tests/ifj26_test.sh $(TARGET)
else ifeq ($(SUITE),lexer)
	bash tests/lexer/lexer_test.sh $(LEXER_DRIVER) $(T)
else ifeq ($(SUITE),semantic)
	bash tests/semantic/semantic_test.sh $(SEMANTIC_DRIVER) $(T)
else ifeq ($(SUITE),examples)
	bash tests/programs_test.sh $(TARGET) tests/examples $(T)
else ifeq ($(SUITE),code)
	bash tests/programs_test.sh $(TARGET) tests/code $(T)
else
	bash tests/parser/parser_test.sh $(PARSER_DRIVER) $(T)
endif

parser lexer semantic examples code:
	@:

#make trace T=<category/test> [V=1]: compile one test, show code, run it in ic26int (V=1 -> -v)
trace: $(TARGET)
	@test -n "$(T)" || (echo "usage: make trace T=01_print/01_int [V=1]"; exit 2)
	@test -f tests/code/$(T).scala || (echo "test 'tests/code/$(T).scala' not found"; exit 2)
	@mkdir -p tests/code/.build/$(dir $(T))
	@echo "=== compiler"; ./$(TARGET) < tests/code/$(T).scala > tests/code/.build/$(T).ifjcode; echo "exit=$$?"
	@echo "=== generated code"; cat -n tests/code/.build/$(T).ifjcode
	@echo "=== interpreter"; $(IC26INT) $(if $(V),-v) tests/code/.build/$(T).ifjcode < tests/code/$(T).in; echo "exit=$$?"
	@echo "=== expected"; cat tests/code/$(T).out; if [ -f tests/code/$(T).rc ]; then echo "(exit=$$(cat tests/code/$(T).rc))"; fi

clean:
	rm -rf tests/code/.build tests/examples/.build
	rm -f src/*.o tests/parser/parser.o $(TARGET) $(LEXER_DRIVER) $(PARSER_DRIVER) $(SEMANTIC_DRIVER) ifj26_is-it-ok_*.log

final: clean
	rm -f $(ZIP)
	zip -r $(ZIP) Makefile rozdeleni rozsireni dokumentace.pdf src
	bash tests/is_it_ok.sh $(ZIP) || (rm -f $(ZIP); exit 1)
