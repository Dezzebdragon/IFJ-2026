#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "lexer.h"
#include "stack_precedence.h"

#define NUM_SYMBOLS  16



// precedence table

Symbols token_to_symbol(token_t token);

void get_precedence(stack *s, Symbols new_symbol);

bool is_oprand(Symbols symbol);

void proccess_expression(stack *s, stack *der_tree);

void precedence_init(stack *s);

void der_tree_init(stack *der_tree);

void precedence_push(stack *s,stack *der_tree, token_t token);