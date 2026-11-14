#ifndef PRECEDENCE_TABLE_H
#define PRECEDENCE_TABLE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "lexer.h"
#include "stack_precedence.h"

#define NUM_SYMBOLS  16

/**
 * @brief Initializes the precedence stack and pushes the bottom marker '$'.
 * @param s Precedence stack to initialize.
 */
void precedence_init(stack *s);

/**
 * @brief Initializes an empty derivation stack.
 * @param der_tree Derivation stack to initialize.
 */
void der_tree_init(stack *der_tree);

/**
 * @brief Processes one token of an expression using precedence analysis.
 *
 * Performs all reductions the token triggers, then shifts it onto the stack.
 * Each reduction appends to der_tree, building the expression in postfix order.
 * A token mapped to '$' (EOL/EOF) finishes the expression.
 *
 * @param s Precedence stack.
 * @param der_tree Derivation stack (output).
 * @param token Next token from the parser.
 */
void precedence_push(stack *s,stack *der_tree, token_t token);

#endif