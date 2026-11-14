/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include "lexer.h"
#include "sym_type.h"


typedef enum{
    AST_PROGRAM,// list of definitions
    AST_FUNC_DEF,// def name(params): type = body
    AST_PARAM,// name : type (type in dtype)
    AST_TYPE_DEF,// type name = union (union type in dtype)
    AST_CLASS_DEF,//case class name(params)
    AST_BLOCK,// list of statements 
    AST_VAL,// val name [: type] = value
    AST_VAR,// var name [: type] = value
    AST_ASSIGN,// name = value
    AST_WHILE,// while cond do body
    AST_FOR,// for name <- from to|until to [by step] [if guard]* do body
    AST_IF,// if cond then a [else b]
    AST_MATCH,// value match { cases }
    AST_CASE,// case pattern [if guard] => body
    AST_RETURN,// return [value]
    AST_BINOP,// left op right
    AST_UNOP,// op operand
    AST_CALL,// name(args) function, builtin or class constructor
    AST_MEMBER,// object.name class attribute
    AST_ID,// variable / parameter use
    AST_LITERAL,// Int, Double, String, Boolean, ()

    // patterns (inside case)
    AST_CASE_LITERAL,// case 0
    AST_CASE_TYPED,// case n: Int (binds name, type in dtype)
    AST_CASE_CLASS,// case Point(a, b)
    AST_CASE_SINK, // case _
} ast_kind_t;

typedef struct ast_t ast_t;

/**
 * @brief AST node, root of the tree is prog node
 */
struct ast_t{
    ast_kind_t kind;
    char *name; //ID, !ID = NULL

    type_t *type; //type, return type

    ast_t *next; // next item in list (defs, statements, params, args, cases, guards)

    union{
        struct { ast_t *defs; } program; // func, type, class

        struct { ast_t *params; ast_t *body; bool is_main; } func;
        struct { ast_t *params; } class_def;
        struct { ast_t *stmts; } block;
        struct { ast_t *value; } ass; // val, var, assign, return

        struct { tok_name_t op; ast_t *left; ast_t *right; } binop;
        struct { tok_name_t op; ast_t *operand; } unop;

        struct { ast_t *cond; ast_t *body; } loop;// while
        struct { ast_t *from; ast_t *to; ast_t *step; // step NULL = default (1)
                 ast_t *guards; ast_t *body; bool inclusive; } for_loop; // inclusive: to = true, until = false

        struct { ast_t *cond, *then_node, *else_node; bool is_expr; } if_node; // else NULL = no else
        struct { ast_t *value, *cases; } match;
        struct { ast_t *pattern, *guard, *body; } case_node;// guard NULL = none

        struct { ast_t *args; } call;
        struct { ast_t *object; } member;
        struct { token_value_t value; } literal;  // kind of literal in type
        struct { ast_t *fields; } class;
    } as;
};

/**
 * @brief initialises program (root) node, call at the start of main
 * @param root pointer to the program node
 */
void ast_init(ast_t *root);

/**
 * @brief creates new zero-initialised node, used by parser rules
 * @param kind kind of the node
 * @return new node, exits with ERR_INTERNAL on allocation failure
 */
ast_t *ast_new(ast_kind_t kind);

/**
 * @brief appends node to the end of linked list (via next)
 * @param list pointer to head of list (head can be NULL)
 * @param node node to append
 */
void ast_append(ast_t **list, ast_t *node);

/**
 * @brief disposes of the entire tree below the root node, root is reset to empty program node
 * @param root program node (NULL is allowed)
 */
void ast_dispose(ast_t *root);

/**
 * @brief prints node and all its data on stderr (debugging)
 * child nodes are printed in short form (kind + name), lists as comma separated items, ex:
 *   node: max
 *   kind: FUNC_DEF
 *   type: Int
 *   params: a: Int, b: Int
 *   body: BLOCK (2 items)
 * @param node node to print (NULL is allowed)
 */
void ast_print_node(ast_t *node);

/**
 * @brief recursively frees node and every node after it in the list
 * @param node list of child branches
 */
static void ast_free_list(ast_t *node);

#endif
