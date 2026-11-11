/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "ast.h"
#include "parser.h"
#include <stdlib.h>
#include <string.h>


void ast_init(ast_t *root){
    if (root == NULL){
        return;
    }
    memset(root, 0, sizeof(ast_t));
    root->kind = AST_PROGRAM;
}

ast_t *ast_new(ast_kind_t kind){
    ast_t *node = calloc(1, sizeof(ast_t));
    if (node == NULL){
        exit_error(ERR_INTERNAL, "failed to allocate memory for ast_node");
    }
    node->kind = kind;
    return node;
}

void ast_append(ast_t **list, ast_t *node){
    if (list == NULL || node == NULL){
        return;
    }
    while (*list != NULL){
        list = &(*list)->next;
    }
    *list = node;
}

static void free_contents(ast_t *node){
    switch (node->kind)
    {
    case AST_PROGRAM:
        ast_free_list(node->as.program.defs);
        break;
    case AST_FUNC_DEF:
        ast_free_list(node->as.func.params);
        ast_free_list(node->as.func.body);
        break;
    case AST_CLASS_DEF:
        ast_free_list(node->as.class_def.params);
        break;
    case AST_BLOCK:
        ast_free_list(node->as.block.stmts);
        break;
    case AST_VAL:
    case AST_VAR:
    case AST_ASSIGN:
    case AST_RETURN:
        ast_free_list(node->as.ass.value);
        break;
    case AST_WHILE:
        ast_free_list(node->as.loop.cond);
        ast_free_list(node->as.loop.body);
        break;
    case AST_FOR:
        ast_free_list(node->as.for_loop.from);
        ast_free_list(node->as.for_loop.to);
        ast_free_list(node->as.for_loop.step);
        ast_free_list(node->as.for_loop.guards);
        ast_free_list(node->as.for_loop.body);
        break;
    case AST_IF:
        ast_free_list(node->as.if_node.cond);
        ast_free_list(node->as.if_node.then_node);
        ast_free_list(node->as.if_node.else_node);
        break;
    case AST_MATCH:
        ast_free_list(node->as.match.value);
        ast_free_list(node->as.match.cases);
        break;
    case AST_CASE:
        ast_free_list(node->as.case_node.pattern);
        ast_free_list(node->as.case_node.guard);
        ast_free_list(node->as.case_node.body);
        break;
    case AST_BINOP:
        ast_free_list(node->as.binop.left);
        ast_free_list(node->as.binop.right);
        break;
    case AST_UNOP:
        ast_free_list(node->as.unop.operand);
        break;
    case AST_CALL:
        ast_free_list(node->as.call.args);
        break;
    case AST_MEMBER:
        ast_free_list(node->as.member.object);
        break;
    case AST_LITERAL:
    case AST_CASE_LITERAL:
        if (node->type != NULL && node->type->type_kind == T_STRING){
            free(node->as.literal.value.s.data);
        }
        break;
    case AST_CASE_CLASS:
        ast_free_list(node->as.class.fields);
        break;
    case AST_PARAM:
    case AST_TYPE_DEF:
    case AST_ID:
    case AST_CASE_TYPED:
    case AST_CASE_SINK:
        break;
    }

    free(node->name);
    type_free(node->type);
}


static void ast_free_list(ast_t *node){
    while (node != NULL){
        ast_t *next = node->next;
        free_contents(node);
        free(node);
        node = next;
    }
}

void ast_dispose(ast_t *root){
    if (root == NULL){
        return;
    }
    free_contents(root);
    ast_free_list(root->next);
}
