/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "sym_table.h"
#include "ast.h"

/**
 * @brief Semantic analysis of the whole program.
 *
 * Sets type of every node, checks type compatibility, inserts Int to Double
 * conversions. Order: type aliases and case classes, main, then unreached functions.
 * Exits by exit_error on error (3, 4, 5, 6, 7, 10, 99).
 *
 * @param p Root (program) node of the AST.
 * @param s Symbol table with global block filled by parser.
 */
void sem_analysis(ast_t *p, tstack *s);

#endif