/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#ifndef PRECEDENCE_STACK_H
#define PRECEDENCE_STACK_H

#include "lexer.h"
#include "ast.h"
#include <stdbool.h>
#include "error.h"

// stack 
typedef enum {
    id_not = 0,
    id_negative,
    id_multipy,
    id_divide,
    id_plus,
    id_minus,
    id_less_than,
    id_less_equal,
    id_greater_than,
    id_greater_equal,
    id_equal,
    id_not_equal,
    id_or,
    id_and,
    id_dot,
    id_foo,
    id_comma,
    id_left_bracket,
    id_right_bracket,
    id_identifier,
    id_dollar,
    // precedence symbols
    yields_precednece,
    takes_precednece,
    equal_precedence,
    // non teminal symbol 'E'
    non_term,
    // error
    id_error
} Symbols;

typedef struct Stack_el
{
    Symbols symbol;
    token_t token;
    ast_t *node; 
    struct Stack_el *next;
} stack_el;

typedef struct  Stack
{
    stack_el *top;
} stack;
 
void prec_stack_init(stack *s);

void prec_stack_dispose(stack *s);

void prec_stack_push(stack *s, Symbols symbol, token_t token);

void prec_stack_push_node(stack *s, Symbols symbol, token_t token, ast_t *node);

void prec_stack_pop(stack *s);

Symbols prec_stack_top_symbol(stack *s);

token_t prec_stack_top_token(stack *s);

ast_t *prec_stack_top_node(stack *s);

bool prec_stack_is_empty(stack *s);

Symbols first_term(stack *s);

#endif
