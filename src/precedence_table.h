/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#ifndef PRECEDENCE_TABLE_H
#define PRECEDENCE_TABLE_H

#include "lexer.h"
#include "stack_precedence.h"
#include "ast.h"

#define NUM_SYMBOLS  21

/**
 * @brief Initializes the precedence stack and pushes the bottom marker '$'.
 * @param s Precedence stack to initialize.
 */
void precedence_init(stack *s);

/**
 * @brief Initializes an empty derivation stack.
 * @param s_postfix Derivation stack to initialize.
 */
void s_postfix_init(stack *s_postfix);

/**
 * @brief Processes one token of an expression using precedence analysis.
 *
 * Performs all reductions the token triggers, then shifts it onto the stack.
 * Each reduction appends to s_postfix, building the expression in postfix order.
 * A token mapped to '$' (EOL/EOF) finishes the expression.
 *
 * @param s Precedence stack.
 * @param s_postfix Derivation stack (output).
 * @param token Next token from the parser.
 */
void precedence_push(stack *s,stack *s_postfix, token_t token);
/**
 * @brief Is called when parser precit end of expresion.
 * @param s Precedence stack.
 * @param s_postfix Derivation stack (output).
 */
ast_t *end_of_exp(stack *s, stack *s_postfix);

/**
 * @brief Pushes an already built subtree (if expression) as an operand.
 * @param s Precedence stack.
 * @param s_postfix Derivation stack (output).
 * @param node Root ast node of IF expression.
 */
void precedence_push_node(stack *s, stack *s_postfix, ast_t *node);


#endif