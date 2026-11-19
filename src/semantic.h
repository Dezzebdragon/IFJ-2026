/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "parser.h"
#include "sym_table.h"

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


//types

/**
 * @brief Replaces alias names in type by their real types (unions are flattened).
 * @param t Type to resolve, freed and replaced if it contains an alias.
 * @return Resolved type.
 */
static type_t *sem_alias_append(type_t *t);

/**
 * @brief Checks if two types are equal (unions regardless of member order).
 * @return true if equal.
 */
static bool type_equal(type_t *a, type_t *b);

/**
 * @brief Checks if union contains type (every member if t is union).
 * @param u Union type.
 * @param t Searched type.
 * @return true if contained.
 */
static bool union_has(type_t *u, type_t *t);

/**
 * @brief Checks if value of type src can be used where target is expected.
 * @return true if compatible (incl. Int to Double).
 */
static bool type_compatible(type_t *target, type_t *src);

/**
 * @brief Checks if type is kind k or union containing kind k.
 * @return true if found.
 */
static bool sem_has_kind(type_t *t, type_kind_t k);


//helpers

/**
 * @brief Finds name in blocks of current function, then in global block.
 * @return Symtable data or NULL if not found.
 */
static tdata *sem_lookup(char *name);

/**
 * @brief Sets new type of given kind to node (old one freed).
 * @return New type of node.
 */
static type_t *sem_set_type(ast_t *n, type_kind_t kind);

/**
 * @brief Sets copy of type t to node (old one freed).
 * @return New type of node.
 */
static type_t *sem_copy_type(ast_t *n, type_t *t);

/**
 * @brief Wraps node into AST_INT_TO_DOUBLE (takes its place in list).
 * @return Conversion node.
 */
static ast_t *sem_convert(ast_t *node);

/**
 * @brief Checks value against target type, converts Int to Double if needed.
 * @param target Expected type.
 * @param value Analysed value node.
 * @param err Error code on mismatch.
 * @param msg Error message on mismatch.
 * @return Node to put back into parent (value or conversion).
 */
static ast_t *sem_fit(type_t *target, ast_t *value, err_code_t err, char *msg);

/**
 * @brief Checks if both binop operands are numeric, converts Int side to Double.
 * @return true if both operands are Int or Double.
 */
static bool sem_numeric_pair(ast_t *n);

/**
 * @brief Checks if node always ends with return (return, block, if with both branches).
 * @return true if it ends with return.
 */
static bool sem_ends_with_return(ast_t *n);

/**
 * @brief Checks case pattern against matched type, binds its names into current block.
 * @param pat Pattern node.
 * @param vt Type of matched value.
 * @return true for pattern that always matches (_).
 */
static bool sem_pattern(ast_t *pat, type_t *vt);


//nodes, each analyses its node and returns its result type

/** @brief Dispatches node by kind, skips already analysed nodes. */
static type_t *sem_analyze(ast_t *n);

/** @brief Variable or parameter use. */
static type_t *sem_id(ast_t *n);

/** @brief Block in its own scope, result is type of last statement. */
static type_t *sem_block(ast_t *n);

/** @brief Function definition, result is its (explicit or inferred) return type. */
static type_t *sem_func(ast_t *f);

/** @brief val / var definition, result is Unit. */
static type_t *sem_val(ast_t *n);

/** @brief Binary operation. */
static type_t *sem_binop(ast_t *n);

/** @brief Unary - or !. */
static type_t *sem_unop(ast_t *n);

/** @brief return [value], result is return type of function. */
static type_t *sem_return(ast_t *n);

/** @brief Call of function, builtin or class constructor. */
static type_t *sem_call(ast_t *n);

/** @brief Assignment to var, result is Unit. */
static type_t *sem_assign(ast_t *n);

/** @brief while loop, result is Unit. */
static type_t *sem_while(ast_t *n);

/** @brief for loop, result is Unit. */
static type_t *sem_for(ast_t *n);

/** @brief if statement or expression, result is common type of branches. */
static type_t *sem_if(ast_t *n);

/** @brief Case class attribute access, result is attribute type. */
static type_t *sem_member(ast_t *n);

/** @brief match expression, result is common type of case bodies. */
static type_t *sem_match(ast_t *n);

/** @brief Type alias or case class definition, result is Unit. */
static type_t *sem_type_def(ast_t *n);

#endif