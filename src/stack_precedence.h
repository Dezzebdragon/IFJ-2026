/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

/**
 * @file stack_precedence.h
 * @brief Precedence stack used during bottom-up expression parsing.
 *
 * Defines the symbol set, stack element, stack structure, and all
 * operations needed by the precedence analyser.
 */

#ifndef PRECEDENCE_STACK_H
#define PRECEDENCE_STACK_H

#include "lexer.h"
#include "ast.h"
#include <stdbool.h>

/**
 * @brief Symbols that can appear on the precedence stack.
 */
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

/**
 * @brief Single element of the precedence stack.
 */
typedef struct Stack_el
{
    Symbols symbol;
    token_t token;
    ast_t *node; 
    struct Stack_el *next;
} stack_el;

/**
 * @brief Precedence stack container.
 */
typedef struct Stack
{
    stack_el *top;
} stack;

/**
 * @brief Initialises a stack to an empty state.
 * @param s Stack to initialise.
 */
void prec_stack_init(stack *s);

/**
 * @brief Frees all elements and resets the stack.
 * @param s Stack to dispose.
 */
void prec_stack_dispose(stack *s);

/**
 * @brief Pushes a symbol/token pair onto the stack.
 * @param s      Destination stack.
 * @param symbol Symbol to push.
 * @param token  Token associated with the symbol.
 */
void prec_stack_push(stack *s, Symbols symbol, token_t token);

/**
 * @brief Pushes a symbol/token/AST-node triple onto the stack.
 * @param s      Destination stack.
 * @param symbol Symbol to push.
 * @param token  Token associated with the symbol.
 * @param node   AST node associated with the symbol.
 */
void prec_stack_push_node(stack *s, Symbols symbol, token_t token, ast_t *node);

/**
 * @brief Removes the top element from the stack.
 * @param s Stack to pop.
 */
void prec_stack_pop(stack *s);

/**
 * @brief Returns the symbol stored in the top element.
 * @param s Stack to query.
 * @return Symbol at the top of the stack.
 */
Symbols prec_stack_top_symbol(stack *s);

/**
 * @brief Returns the token stored in the top element.
 * @param s Stack to query.
 * @return Token at the top of the stack.
 */
token_t prec_stack_top_token(stack *s);

/**
 * @brief Returns the AST node pointer stored in the top element.
 * @param s Stack to query.
 * @return AST node at the top of the stack, or NULL if none.
 */
ast_t *prec_stack_top_node(stack *s);

/**
 * @brief Checks whether the stack is empty.
 * @param s Stack to check.
 * @return true if the stack has no elements, false otherwise.
 */
bool prec_stack_is_empty(stack *s);

/**
 * @brief Returns the symbol of the topmost terminal, skipping non-terminals.
 * @param s Stack to search.
 * @return Symbol of the first terminal found from the top.
 */
Symbols first_term(stack *s);

#endif
