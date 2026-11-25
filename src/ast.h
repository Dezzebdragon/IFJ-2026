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

#define AST_MAX_CHILDREN 5

typedef enum{
    SEM_UNCHECKED,//not visited yet
    SEM_WORKING, //being analysed, children not finished
    SEM_DONE //node and all its children checked
} sem_state_t;

typedef enum{
    AST_PROGRAM,         // 0: list of definitions
    AST_FUNC_DEF,        // 1: def name(params): type = body
    AST_PARAM,           // 2: name : type (type in dtype)
    AST_TYPE_DEF,        // 3: type name = union (union type in dtype)
    AST_CLASS_DEF,       // 4: case class name(params)
    AST_BLOCK,           // 5: list of statements
    AST_VAL,             // 6: val name [: type] = value
    AST_VAR,             // 7: var name [: type] = value
    AST_ASSIGN,          // 8: name = value
    AST_WHILE,           // 9: while cond do body
    AST_FOR,             // 10: for name <- from to|until to [by step] [if guard]* do body
    AST_IF,              // 11: if cond then a [else b]
    AST_MATCH,           // 12: value match { cases }
    AST_CASE,            // 13: case pattern [if guard] => body
    AST_RETURN,          // 14: return [value]
    AST_BINOP,           // 15: left op right
    AST_UNOP,            // 16: op operand
    AST_CALL,            // 17: name(args) function, builtin or class constructor
    AST_MEMBER,          // 18: object.name class attribute
    AST_ID,              // 19: variable / parameter use
    AST_LITERAL,         // 20: Int, Double, String, Boolean, ()

    // patterns (inside case)
    AST_CASE_LITERAL,    // 21: case 0
    AST_CASE_TYPED,      // 22: case n: Int (binds name, type in dtype)
    AST_CASE_CLASS,      // 23: case Point(a, b)
    AST_CASE_SINK,       // 24: case _

    // conversion
    AST_INT_TO_DOUBLE    // 25: used by code gen
} ast_kind_t;

typedef struct ast_t ast_t;

/**
 * @brief AST node, root of the tree is prog node
 */
struct ast_t{
    ast_kind_t kind;
    sem_state_t state;
    char *name; //ID, !ID = NULL
    type_t *type; //type, return type
    int shadow; //used by code gen 
    ast_t *next; // next item in list (defs, statements, params, args, cases, guards)

    union{
        struct { ast_t *defs; } program; // func, type, class

        struct { ast_t *params; ast_t *body; bool is_main; } func;
        struct { ast_t *params; } class_def;
        struct { ast_t *stmts; } block;
        struct { ast_t *value; } ass; // val, var, assign, return

        struct { tok_name_t op; ast_t *left; ast_t *right; } binop;
        struct { tok_name_t op; ast_t *operand; } unop;
        struct { ast_t *operand; } conv; // converts type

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
 * @brief returns child of node by index, child is head of a list (linked by next)
 * @param node parent node
 * @param i index of child (0 .. AST_MAX_CHILDREN - 1)
 * @return child, NULL if node has no child with this index
 */
ast_t *ast_child(ast_t *node, int i);

/**
 * @brief counts nodes in list
 * @param list head of list
 * @return number of nodes
 */
int ast_list_len(ast_t *list);

/**
 * @brief returns last node of list
 * @param list head of list
 * @return last node, NULL for empty list
 */
ast_t *ast_list_last(ast_t *list);

/**
 * @brief prints tree below node on stderr (debugging), one node per line,
 * children are indented under their parent:
 *   KIND name op/value : type
 * @param node root of printed tree (NULL is allowed)
 */
void ast_print(ast_t *node);
#endif
