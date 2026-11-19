/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)

Black-box test driver for the semantic analysis.
Reads IFJ26 source from stdin and runs the same steps as main of the
compiler (parser, check of undefined global symbols, check of @main,
sem_analysis). After a successful analysis it prints the typed AST on
stdout, one node per line, children indented by 2 spaces:

    KIND [name] [operator | literal] : <type assigned by semantic analysis>

Types:    Int, Double, String, Unit, Boolean, Any, <class name>, A | B (union),
          ? = type not known (statement if with branches of mixed types),
          nothing after the kind = node has no type
INT_TO_DOUBLE nodes show implicit conversions inserted by the analysis.

On an error exit_error prints the message on stderr and exits with
the error code, nothing is printed on stdout.
*/

/* parser.c is included so the driver can initialise its static structures
   (symtable, precedence stacks, has_main); its own main is renamed */
#define main ifj26_main
#include "../../src/parser.c"
#undef main

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *kind_str(ast_kind_t kind)
{
    switch (kind) {
        case AST_PROGRAM:       return "PROGRAM";
        case AST_FUNC_DEF:      return "FUNC_DEF";
        case AST_PARAM:         return "PARAM";
        case AST_TYPE_DEF:      return "TYPE_DEF";
        case AST_CLASS_DEF:     return "CLASS_DEF";
        case AST_BLOCK:         return "BLOCK";
        case AST_VAL:           return "VAL";
        case AST_VAR:           return "VAR";
        case AST_ASSIGN:        return "ASSIGN";
        case AST_WHILE:         return "WHILE";
        case AST_FOR:           return "FOR";
        case AST_IF:            return "IF";
        case AST_MATCH:         return "MATCH";
        case AST_CASE:          return "CASE";
        case AST_RETURN:        return "RETURN";
        case AST_BINOP:         return "BINOP";
        case AST_UNOP:          return "UNOP";
        case AST_CALL:          return "CALL";
        case AST_MEMBER:        return "MEMBER";
        case AST_ID:            return "ID";
        case AST_LITERAL:       return "LITERAL";
        case AST_CASE_LITERAL:  return "CASE_LITERAL";
        case AST_CASE_TYPED:    return "CASE_TYPED";
        case AST_CASE_CLASS:    return "CASE_CLASS";
        case AST_CASE_SINK:     return "CASE_SINK";
        case AST_INT_TO_DOUBLE: return "INT_TO_DOUBLE";
    }
    return "?";
}

static const char *op_str(tok_name_t op)
{
    switch (op) {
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

static void print_type(type_t *t)
{
    switch (t->type_kind) {
        case T_UNKNOWN: fputs("?", stdout); break;
        case T_INT:     fputs("Int", stdout); break;
        case T_DOUBLE:  fputs("Double", stdout); break;
        case T_STRING:  fputs("String", stdout); break;
        case T_UNIT:    fputs("Unit", stdout); break;
        case T_BOOL:    fputs("Boolean", stdout); break;
        case T_ANY:     fputs("Any", stdout); break;
        case T_CLASS:
            fputs(t->class_name != NULL ? t->class_name : "?", stdout);
            break;
        case T_UNION:
            for (union_elem *e = t->members; e != NULL; e = e->next) {
                print_type(e->union_type);
                if (e->next != NULL) {
                    fputs(" | ", stdout);
                }
            }
            break;
    }
}

/* literal value, kind is taken from the node type */
static void print_literal(ast_t *node)
{
    switch (node->type != NULL ? node->type->type_kind : T_UNKNOWN) {
        case T_INT:    printf(" %d", node->as.literal.value.i); break;
        case T_DOUBLE: printf(" %g", node->as.literal.value.d); break;
        case T_STRING: printf(" \"%s\"", node->as.literal.value.s.data); break;
        case T_BOOL:   fputs(node->as.literal.value.i ? " true" : " false", stdout); break;
        case T_UNIT:   fputs(" ()", stdout); break;
        default:       fputs(" ?", stdout);
    }
}

/* prints list of nodes (linked by next) and their children */
static void print_tree(ast_t *node, int depth)
{
    for (; node != NULL; node = node->next) {
        for (int i = 0; i < depth; i++) {
            fputs("  ", stdout);
        }
        fputs(kind_str(node->kind), stdout);
        if (node->name != NULL) {
            printf(" %s", node->name);
        }
        if (node->kind == AST_BINOP) {
            printf(" %s", op_str(node->as.binop.op));
        }
        if (node->kind == AST_UNOP) {
            printf(" %s", op_str(node->as.unop.op));
        }
        if (node->kind == AST_LITERAL || node->kind == AST_CASE_LITERAL) {
            print_literal(node);
        }
        if (node->type != NULL) {
            fputs(" : ", stdout);
            print_type(node->type);
        }
        putchar('\n');

        for (int i = 0; i < AST_MAX_CHILDREN; i++) {
            print_tree(ast_child(node, i), depth + 1);
        }
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    sym_init(&sym_s);
    ast_init(&prog);
    precedence_init(&pre_s);
    s_postfix_init(&pre_p);
    sym_inject_builtins();

    n_prog(&prog);

    /* same checks as main of the compiler */
    if (!sym_check_global(&sym_s)) {
        exit_error(ERR_UNDEF, "undefined type");
    }
    if (!has_main) {
        exit_error(ERR_UNDEF, "missing main function");
    }

    sem_analysis(&prog, &sym_s);

    print_tree(&prog, 0);

    return 0;   // tree is freed by the OS
}
