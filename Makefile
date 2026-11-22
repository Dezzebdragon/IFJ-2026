#Project: Implementace překladače imperativního jazyka IFJ26.
#Varianta: vv-BVS
#Author: Daniel Christopher Vuckan (xvuckad00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g

TARGET = src/ifj26
OBJS = $(patsubst %.c,%.o,$(wildcard src/*.c))
INPUT = tests/ifj26/template.txt
SUITE = $(filter parser lexer semantic examples,$(MAKECMDGOALS))
LEXER_DRIVER = tests/lexer/lexer_driver
PARSER_DRIVER = tests/parser/parser_driver
SEMANTIC_DRIVER = tests/semantic/semantic_driver

ZIP = xvuckad00.zip

.PHONY: build all run full test parser lexer semantic examples clean final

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

#make test | make test lexer|parser|semantic|examples [T=<test_name>]
#examples: compiles official examples, runs them in ic26int (IC26INT=<path>) and compares output
test: $(if $(filter lexer,$(SUITE)),$(LEXER_DRIVER),$(if $(filter parser,$(SUITE)),$(PARSER_DRIVER),$(if $(filter semantic,$(SUITE)),$(SEMANTIC_DRIVER),$(TARGET))))
ifeq ($(SUITE),)
	bash tests/ifj26_test.sh $(TARGET)
else ifeq ($(SUITE),lexer)
	bash tests/lexer/lexer_test.sh $(LEXER_DRIVER) $(T)
else ifeq ($(SUITE),semantic)
	bash tests/semantic/semantic_test.sh $(SEMANTIC_DRIVER) $(T)
else ifeq ($(SUITE),examples)
	bash tests/examples/examples_test.sh $(TARGET) $(T)
else
	bash tests/parser/parser_test.sh $(PARSER_DRIVER) $(T)
endif

parser lexer semantic examples:
	@:

clean:
	rm -f src/*.o tests/parser/parser.o $(TARGET) $(LEXER_DRIVER) $(PARSER_DRIVER) $(SEMANTIC_DRIVER) ifj26_is-it-ok_*.log

final: clean
	rm -f $(ZIP)
	zip -r $(ZIP) Makefile rozdeleni rozsireni dokumentace.pdf src
	bash tests/is_it_ok.sh $(ZIP) || (rm -f $(ZIP); exit 1)
