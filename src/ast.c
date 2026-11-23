/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "ast.h"
#include "error.h"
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

ast_t *ast_child(ast_t *node, int i){
    if (node == NULL)
    {
        return NULL;
    }

    switch (node->kind)
    {
    case AST_PROGRAM:
        if (i == 0) return node->as.program.defs;
        break;
    case AST_INT_TO_DOUBLE:
        if (i == 0) return node->as.conv.operand;
        break;
    case AST_FUNC_DEF:
        if (i == 0) return node->as.func.params;
        if (i == 1) return node->as.func.body;
        break;
    case AST_CLASS_DEF:
        if (i == 0) return node->as.class_def.params;
        break;
    case AST_BLOCK:
        if (i == 0) return node->as.block.stmts;
        break;
    case AST_VAL:
    case AST_VAR:
    case AST_ASSIGN:
    case AST_RETURN:
        if (i == 0) return node->as.ass.value;
        break;
    case AST_WHILE:
        if (i == 0) return node->as.loop.cond;
        if (i == 1) return node->as.loop.body;
        break;
    case AST_FOR:
        if (i == 0) return node->as.for_loop.from;
        if (i == 1) return node->as.for_loop.to;
        if (i == 2) return node->as.for_loop.step;
        if (i == 3) return node->as.for_loop.guards;
        if (i == 4) return node->as.for_loop.body;
        break;
    case AST_IF:
        if (i == 0) return node->as.if_node.cond;
        if (i == 1) return node->as.if_node.then_node;
        if (i == 2) return node->as.if_node.else_node;
        break;
    case AST_MATCH:
        if (i == 0) return node->as.match.value;
        if (i == 1) return node->as.match.cases;
        break;
    case AST_CASE:
        if (i == 0) return node->as.case_node.pattern;
        if (i == 1) return node->as.case_node.guard;
        if (i == 2) return node->as.case_node.body;
        break;
    case AST_BINOP:
        if (i == 0) return node->as.binop.left;
        if (i == 1) return node->as.binop.right;
        break;
    case AST_UNOP:
        if (i == 0) return node->as.unop.operand;
        break;
    case AST_CALL:
        if (i == 0) return node->as.call.args;
        break;
    case AST_MEMBER:
        if (i == 0) return node->as.member.object;
        break;
    case AST_CASE_CLASS:
        if (i == 0) return node->as.class.fields;
        break;
    case AST_PARAM:
    case AST_TYPE_DEF:
    case AST_ID:
    case AST_LITERAL:
    case AST_CASE_LITERAL:
    case AST_CASE_TYPED:
    case AST_CASE_SINK:
        break;
    }
    return NULL;
}

int ast_list_len(ast_t *list){
    int n = 0;
    while (list != NULL)
    {
        n++;
        list = list->next;
    }
    return n;
}

ast_t *ast_list_last(ast_t *list){
    if (list == NULL)
    {
        return NULL;
    }
    while (list->next != NULL)
    {
        list = list->next;
    }
    return list;
}

static void ast_free_tree(ast_t *node){
    while (node != NULL)
    {
        //save next before free
        ast_t *next = node->next;

        //free children
        for (int i = 0; i < AST_MAX_CHILDREN; i++)
        {
            ast_free_tree(ast_child(node, i));
        }

        //string free string
        if ((node->kind == AST_LITERAL || node->kind == AST_CASE_LITERAL) && node->type != NULL && node->type->type_kind == T_STRING)
        {
            free(node->as.literal.value.s.data);
        }

        free(node->name);
        type_free(node->type);
        free(node);
        node = next;
    }
}

void ast_dispose(ast_t *root){
    if (root == NULL)
    {
        return;
    }

    ast_free_tree(root->as.program.defs);

    free(root->name);
    type_free(root->type);
}

/*
AI
model: claude 5.5
mode: plan-mode
prompt:
create a function ast_print(ast_t *node) to print ast tree that will be used in debugging
the function will print given node and all its children after it
comment everything, use snake case naming convention, do not touch anything else  
*/

//name of node kind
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
    case AST_INT_TO_DOUBLE:return "CAONV_TODOUBLE";
    }
    return "?";
}

//text of operator token
static const char *op_name(tok_name_t op){
    switch (op)
    {
    case TOK_STAR:       return "*";
    case TOK_DIV:        return "/";
    case TOK_PLUS:       return "+";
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

//prints type, union as Int | String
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
        if (t->class_name != NULL)
        {
            fputs(t->class_name, stderr);
        }
        else
        {
            fputs("?", stderr);
        }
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
//prints value of literal, which field is used depends on its type
static void print_literal(ast_t *node){
    if (node->type == NULL)
    {
        fputs("?", stderr);
        return;
    }

    switch (node->type->type_kind)
    {
    case T_INT:    fprintf(stderr, "%d", node->as.literal.value.i); break;
    case T_DOUBLE: fprintf(stderr, "%g", node->as.literal.value.d); break;
    case T_STRING: fprintf(stderr, "\"%s\"", node->as.literal.value.s.data); break;
    case T_BOOL:
        if (node->as.literal.value.i)
        {
            fputs("true", stderr);
        }
        else
        {
            fputs("false", stderr);
        }
        break;
    case T_UNIT:   fputs("()", stderr); break;
    default:       fputs("?", stderr);
    }
}

//prints one line: indent, kind, name, operator or value, type
static void print_line(ast_t *node, int depth){
    for (int i = 0; i < depth; i++)
    {
        fputs("  ", stderr);
    }

    fputs(kind_name(node->kind), stderr);

    if (node->name != NULL)
    {
        fprintf(stderr, " %s", node->name);
    }
    if (node->kind == AST_BINOP)
    {
        fprintf(stderr, " %s", op_name(node->as.binop.op));
    }
    if (node->kind == AST_UNOP)
    {
        fprintf(stderr, " %s", op_name(node->as.unop.op));
    }
    if (node->kind == AST_LITERAL || node->kind == AST_CASE_LITERAL)
    {
        fputc(' ', stderr);
        print_literal(node);
    }
    if (node->type != NULL)
    {
        fputs(" : ", stderr);
        print_type(node->type);
    }

    fputc('\n', stderr);
}

//prints list of nodes and their children, children one level
static void print_tree(ast_t *node, int depth){
    while (node != NULL)
    {
        print_line(node, depth);

        for (int i = 0; i < AST_MAX_CHILDREN; i++)
        {
            print_tree(ast_child(node, i), depth + 1);
        }

        node = node->next;
    }
}

void ast_print(ast_t *node){
    print_tree(node, 0);
}
