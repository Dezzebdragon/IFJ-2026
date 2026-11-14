/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "ast.h"
#include "parser.h"
#include <stdio.h>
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

static const char *kind_name(ast_kind_t kind){
    switch (kind)
    {
    case AST_PROGRAM:      return "PROGRAM";
    case AST_FUNC_DEF:     return "FUNC_DEF";
    case AST_PARAM:        return "PARAM";
    case AST_TYPE_DEF:     return "TYPE_DEF";
    case AST_CLASS_DEF:    return "CLASS_DEF";
    case AST_BLOCK:        return "BLOCK";
    case AST_VAL:          return "VAL";
    case AST_VAR:          return "VAR";
    case AST_ASSIGN:       return "ASSIGN";
    case AST_WHILE:        return "WHILE";
    case AST_FOR:          return "FOR";
    case AST_IF:           return "IF";
    case AST_MATCH:        return "MATCH";
    case AST_CASE:         return "CASE";
    case AST_RETURN:       return "RETURN";
    case AST_BINOP:        return "BINOP";
    case AST_UNOP:         return "UNOP";
    case AST_CALL:         return "CALL";
    case AST_MEMBER:       return "MEMBER";
    case AST_ID:           return "ID";
    case AST_LITERAL:      return "LITERAL";
    case AST_CASE_LITERAL: return "CASE_LITERAL";
    case AST_CASE_TYPED:   return "CASE_TYPED";
    case AST_CASE_CLASS:   return "CASE_CLASS";
    case AST_CASE_SINK:    return "CASE_SINK";
    }
    return "?";
}

static const char *op_name(tok_name_t op){
    switch (op)
    {
    case TOK_STAR:       return "*";
    case TOK_DIV:        return "/";
    case TOK_PLUS:       return "+";
    case TOK_CONCAT:     return "++";
    case TOK_MINUS:      return "-";
    case TOK_LESS:       return "<";
    case TOK_LESS_EQ:    return "<=";
    case TOK_GREATER:    return ">";
    case TOK_GREATER_EQ: return ">=";
    case TOK_EQUALS:     return "==";
    case TOK_NOT_EQ:     return "!=";
    case TOK_AND:        return "&&";
    case TOK_OR_2:       return "||";
    case TOK_NOT:        return "!";
    default:             return "?";
    }
}

/**
 * @brief prints type, union members separated by '|'
 */
static void print_type(type_t *t){
    if (t == NULL)
    {
        fputs("none", stderr);
        return;
    }
    switch (t->type_kind)
    {
    case T_UNKNOWN: fputs("unknown", stderr); break;
    case T_INT:     fputs("Int", stderr); break;
    case T_DOUBLE:  fputs("Double", stderr); break;
    case T_STRING:  fputs("String", stderr); break;
    case T_UNIT:    fputs("Unit", stderr); break;
    case T_BOOL:    fputs("Boolean", stderr); break;
    case T_ANY:     fputs("Any", stderr); break;
    case T_CLASS:
        fputs(t->class_name != NULL ? t->class_name : "?", stderr);
        break;
    case T_UNION:
        for (union_elem *e = t->members; e != NULL; e = e->next)
        {
            print_type(e->union_type);
            if (e->next != NULL)
            {
                fputs(" | ", stderr);
            }
        }
        break;
    }
}

/**
 * @brief prints literal value, kind of literal is taken from node type
 */
static void print_literal(ast_t *node){
    type_kind_t k = node->type != NULL ? node->type->type_kind : T_UNKNOWN;
    switch (k)
    {
    case T_INT:    fprintf(stderr, "%d", node->as.literal.value.i); break;
    case T_DOUBLE: fprintf(stderr, "%g", node->as.literal.value.d); break;
    case T_STRING:
        fprintf(stderr, "\"%s\"", node->as.literal.value.s.data != NULL ? node->as.literal.value.s.data : "");
        break;
    case T_BOOL:   fputs(node->as.literal.value.i ? "true" : "false", stderr); break;
    case T_UNIT:   fputs("()", stderr); break;
    default:       fputs("?", stderr);
    }
}

/**
 * @brief counts nodes in list
 */
static int list_len(ast_t *list){
    int n = 0;
    for (; list != NULL; list = list->next)
    {
        n++;
    }
    return n;
}

/**
 * @brief prints node in short form (one item of list or child of printed node)
 */
static void print_short(ast_t *node){
    if (node == NULL)
    {
        fputs("NULL", stderr);
        return;
    }

    switch (node->kind)
    {
    case AST_PARAM:
    case AST_CASE_TYPED:
        fprintf(stderr, "%s: ", node->name != NULL ? node->name : "?");
        print_type(node->type);
        break;
    case AST_ID:
        fputs(node->name != NULL ? node->name : "?", stderr);
        break;
    case AST_LITERAL:
    case AST_CASE_LITERAL:
        print_literal(node);
        break;
    case AST_CASE_SINK:
        fputs("_", stderr);
        break;
    case AST_BINOP:
        fprintf(stderr, "BINOP %s", op_name(node->as.binop.op));
        break;
    case AST_UNOP:
        fprintf(stderr, "UNOP %s", op_name(node->as.unop.op));
        break;
    case AST_BLOCK:
        fprintf(stderr, "BLOCK (%d items)", list_len(node->as.block.stmts));
        break;
    default:
        fputs(kind_name(node->kind), stderr);
        if (node->name != NULL)
        {
            fprintf(stderr, " %s", node->name);
        }
    }
}

/**
 * @brief prints "label: child" line
 */
static void print_child(const char *label, ast_t *node){
    fprintf(stderr, "%s: ", label);
    print_short(node);
    fputc('\n', stderr);
}

/**
 * @brief prints "label: item, item, ..." line, "none" for empty list
 */
static void print_list(const char *label, ast_t *list){
    fprintf(stderr, "%s: ", label);
    if (list == NULL)
    {
        fputs("none", stderr);
    }
    for (ast_t *n = list; n != NULL; n = n->next)
    {
        print_short(n);
        if (n->next != NULL)
        {
            fputs(", ", stderr);
        }
    }
    fputc('\n', stderr);
}

void ast_print_node(ast_t *node){
    if (node == NULL)
    {
        fputs("node: NULL\n", stderr);
        return;
    }

    fprintf(stderr, "node: %s\n", node->name != NULL ? node->name : "-");
    fprintf(stderr, "kind: %s\n", kind_name(node->kind));
    fputs("type: ", stderr);
    print_type(node->type);
    fputc('\n', stderr);

    switch (node->kind)
    {
    case AST_PROGRAM:
        print_list("defs", node->as.program.defs);
        break;
    case AST_FUNC_DEF:
        fprintf(stderr, "main: %s\n", node->as.func.is_main ? "yes" : "no");
        print_list("params", node->as.func.params);
        print_child("body", node->as.func.body);
        break;
    case AST_CLASS_DEF:
        print_list("params", node->as.class_def.params);
        break;
    case AST_BLOCK:
        print_list("stmts", node->as.block.stmts);
        break;
    case AST_VAL:
    case AST_VAR:
    case AST_ASSIGN:
    case AST_RETURN:
        print_child("value", node->as.ass.value);
        break;
    case AST_WHILE:
        print_child("cond", node->as.loop.cond);
        print_child("body", node->as.loop.body);
        break;
    case AST_FOR:
        fprintf(stderr, "range: %s\n", node->as.for_loop.inclusive ? "to" : "until");
        print_child("from", node->as.for_loop.from);
        print_child("to", node->as.for_loop.to);
        print_child("step", node->as.for_loop.step);
        print_list("guards", node->as.for_loop.guards);
        print_child("body", node->as.for_loop.body);
        break;
    case AST_IF:
        fprintf(stderr, "is_expr: %s\n", node->as.if_node.is_expr ? "yes" : "no");
        print_child("cond", node->as.if_node.cond);
        print_child("then", node->as.if_node.then_node);
        print_child("else", node->as.if_node.else_node);
        break;
    case AST_MATCH:
        print_child("value", node->as.match.value);
        print_list("cases", node->as.match.cases);
        break;
    case AST_CASE:
        print_child("pattern", node->as.case_node.pattern);
        print_child("guard", node->as.case_node.guard);
        print_child("body", node->as.case_node.body);
        break;
    case AST_BINOP:
        fprintf(stderr, "op: %s\n", op_name(node->as.binop.op));
        print_child("left", node->as.binop.left);
        print_child("right", node->as.binop.right);
        break;
    case AST_UNOP:
        fprintf(stderr, "op: %s\n", op_name(node->as.unop.op));
        print_child("operand", node->as.unop.operand);
        break;
    case AST_CALL:
        print_list("args", node->as.call.args);
        break;
    case AST_MEMBER:
        print_child("object", node->as.member.object);
        break;
    case AST_LITERAL:
    case AST_CASE_LITERAL:
        fputs("value: ", stderr);
        print_literal(node);
        fputc('\n', stderr);
        break;
    case AST_CASE_CLASS:
        print_list("fields", node->as.class.fields);
        break;
    case AST_PARAM:
    case AST_TYPE_DEF:
    case AST_ID:
    case AST_CASE_TYPED:
    case AST_CASE_SINK:
        break; // no children
    }
    fputc('\n', stderr);
}
