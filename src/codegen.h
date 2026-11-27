/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00), Viktor  Ševčík (xsevciv00)
*/

#ifndef CODEGEN_H
#define CODEGEN_H
#include "ast.h"

#define BUILTIN_COUNT 13
typedef bool used_builtin_t[BUILTIN_COUNT];

/**
 * @brief Looks up a case class by name.
 * @param name Class name.
 * @return The class definition node, NULL if there is none.
 */
ast_t *class_def_find(const char *name);

/**
 * @brief Gets the array slot of a class field.
 *
 * Slot 0 is taken by the class tag, so fields start at 1.
 *
 * @param cls   Class definition node.
 * @param field Field name.
 * @return Slot number, -1 if the field isn't in the class.
 */
int class_field_slot(ast_t *cls, const char *field);

/**
 * @brief Prints a literal as an IFJcode26 constant, e.g. int@5.
 * @param lit Literal node.
 */
void print_const(ast_t *lit);

/**
 * @brief Checks the runtime type of GF@$TMP1 against one type name.
 *
 * Jumps to fail if it differs. Clobbers GF@$TMP2.
 *
 * @param rt   Type name as IFJcode26 spells it ("int", "float", ...).
 * @param fail Label to jump to on mismatch.
 */
void print_runtime_type(const char *rt, const char *fail);

/**
 * @brief Checks that GF@$TMP1 fits the static type t.
 *
 * Unions pass if any member passes, T_ANY always passes.
 *
 * @param t    Type to check, NULL does nothing.
 * @param fail Label to jump to on mismatch.
 */
void print_type_test(type_t *t, const char *fail);

/**
 * @brief Matches GF@$TMP1 against a pattern of a match case.
 *
 * Variables bound by the pattern are set when it matches.
 *
 * @param pat  Pattern node.
 * @param fail Label to jump to when it doesn't match.
 */
void print_pattern(ast_t *pat, const char *fail);

/**
 * @brief Defines the parameter variables and pops their values off the stack.
 *
 * Recursive, because the last argument is on top of the stack.
 *
 * @param node First parameter of the list.
 */
void init_params(ast_t *node);

/**
 * @brief Prints DEFVAR for every local variable found in a subtree.
 * @param node Subtree root, NULL is fine.
 */
void find_declarations(ast_t *node);

/**
 * @brief Generates IFJcode26 for a node and everything under it.
 * @param node Usually the program root.
 */
void generate_node(ast_t *node);

/**
 * @brief Prints the code of the builtin functions the program actually uses.
 *
 * Lives in builtin_func.c.
 *
 * @param used One flag per builtin, true if it is used.
 */
void generate_builtin_func(used_builtin_t used);

#endif
