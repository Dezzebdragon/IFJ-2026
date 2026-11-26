/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00)
*/

#ifndef CODEGEN_H
#define CODEGEN_H
#include "ast.h"

#define BUILTIN_COUNT 13
typedef bool used_builtin_t[BUILTIN_COUNT];

void generate_node(ast_t *node);

void generate_builtin_func(used_builtin_t used);

#endif