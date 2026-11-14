/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)

Black-box test driver for the parser module.
Reads IFJ26 source from stdin, runs the parser (n_prog) and prints the
resulting AST on stdout, one node per line, children indented by 2 spaces.
Child nodes that belong to a specific field are prefixed by the field name:

    PROGRAM
      FUNC_DEF f: Unit
        param: PARAM a: Int
        body: BLOCK
          RETURN
            value: NULL

Types:    Int, Double, String, Unit, Boolean, <class name>, A | B (union)
Literals: INT <n>, DOUBLE <hex float>, STRING "<escaped>", BOOL true|false
NULL is printed for a missing child (e.g. return without value, or an
expression the precedence module does not build yet).

On a syntax / semantic error the parser calls exit_error, which prints the
message on stderr and exits with the error code (2 = syntax error).

With argument --nodes every node of the tree is additionally printed on
stderr by ast_print_node (also when the parser exits on error), used by
parser_test.sh to show details of failed tests.
*/

#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_node(const char *label, ast_t *node, int depth);

static void indent(int depth)
{
    for (int i = 0; i < depth; i++) {
        fputs("  ", stdout);
    }
}

static void print_string(const char *s)
{
    putchar('"');
    for (; s != NULL && *s != '\0'; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
            case '\n': fputs("\\n", stdout); break;
            case '\t': fputs("\\t", stdout); break;
            case '\r': fputs("\\r", stdout); break;
            case '\\': fputs("\\\\", stdout); break;
            case '"':  fputs("\\\"", stdout); break;
            default:
                if (c < 32 || c >= 127) {
                    printf("\\x%02X", c);
                } else {
                    putchar(c);
                }
        }
    }
    putchar('"');
}

static void print_type(type_t *t)
{
    if (t == NULL) {
        fputs("?", stdout);
        return;
    }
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

/* ": Type" suffix, only when the type is declared */
static void print_opt_type(type_t *t)
{
    if (t != NULL) {
        fputs(": ", stdout);
        print_type(t);
    }
}

/* literal value, kind is taken from the node type */
static void print_literal(ast_t *node)
{
    type_kind_t k = node->type != NULL ? node->type->type_kind : T_UNKNOWN;
    switch (k) {
        case T_INT:
            printf("INT %d", node->as.literal.value.i);
            break;
        case T_DOUBLE:
            printf("DOUBLE %a", node->as.literal.value.d);
            break;
        case T_STRING:
            fputs("STRING ", stdout);
            print_string(node->as.literal.value.s.data);
            break;
        case T_BOOL:
            printf("BOOL %s", node->as.literal.value.i ? "true" : "false");
            break;
        case T_UNIT:
            fputs("UNIT", stdout);
            break;
        default:
            fputs("?", stdout);
    }
}

static const char *op_name(tok_name_t op)
{
    switch (op) {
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

/* prints every node of a list (linked by next) with the same label */
static void print_list(const char *label, ast_t *list, int depth)
{
    for (ast_t *n = list; n != NULL; n = n->next) {
        print_node(label, n, depth);
    }
}

static void print_node(const char *label, ast_t *node, int depth)
{
    indent(depth);
    if (label != NULL) {
        printf("%s: ", label);
    }
    if (node == NULL) {
        puts("NULL");
        return;
    }

    switch (node->kind) {
        case AST_PROGRAM:
            puts("PROGRAM");
            print_list(NULL, node->as.program.defs, depth + 1);
            break;

        case AST_FUNC_DEF:
            printf("FUNC_DEF %s", node->name);
            print_opt_type(node->type);
            puts(node->as.func.is_main ? " @main" : "");
            print_list("param", node->as.func.params, depth + 1);
            print_node("body", node->as.func.body, depth + 1);
            break;

        case AST_PARAM:
            printf("PARAM %s", node->name);
            print_opt_type(node->type);
            putchar('\n');
            break;

        case AST_TYPE_DEF:
            printf("TYPE_DEF %s = ", node->name);
            print_type(node->type);
            putchar('\n');
            break;

        case AST_CLASS_DEF:
            printf("CLASS_DEF %s\n", node->name);
            print_list("param", node->as.class_def.params, depth + 1);
            break;

        case AST_BLOCK:
            puts("BLOCK");
            print_list(NULL, node->as.block.stmts, depth + 1);
            break;

        case AST_VAL:
        case AST_VAR:
            printf("%s %s", node->kind == AST_VAL ? "VAL" : "VAR", node->name);
            print_opt_type(node->type);
            putchar('\n');
            print_node("value", node->as.ass.value, depth + 1);
            break;

        case AST_ASSIGN:
            printf("ASSIGN %s\n", node->name);
            print_node("value", node->as.ass.value, depth + 1);
            break;

        case AST_RETURN:
            puts("RETURN");
            print_node("value", node->as.ass.value, depth + 1);
            break;

        case AST_WHILE:
            puts("WHILE");
            print_node("cond", node->as.loop.cond, depth + 1);
            print_node("body", node->as.loop.body, depth + 1);
            break;

        case AST_FOR:
            printf("FOR %s %s\n", node->name,
                   node->as.for_loop.inclusive ? "to" : "until");
            print_node("from", node->as.for_loop.from, depth + 1);
            print_node("to", node->as.for_loop.to, depth + 1);
            if (node->as.for_loop.step != NULL) {
                print_node("by", node->as.for_loop.step, depth + 1);
            }
            print_list("guard", node->as.for_loop.guards, depth + 1);
            print_node("body", node->as.for_loop.body, depth + 1);
            break;

        case AST_IF:
            puts(node->as.if_node.is_expr ? "IF (value)" : "IF");
            print_node("cond", node->as.if_node.cond, depth + 1);
            print_node("then", node->as.if_node.then_node, depth + 1);
            if (node->as.if_node.else_node != NULL) {
                print_node("else", node->as.if_node.else_node, depth + 1);
            }
            break;

        case AST_MATCH:
            puts("MATCH");
            print_node("value", node->as.match.value, depth + 1);
            print_list("case", node->as.match.cases, depth + 1);
            break;

        case AST_CASE:
            puts("CASE");
            print_node("pattern", node->as.case_node.pattern, depth + 1);
            if (node->as.case_node.guard != NULL) {
                print_node("guard", node->as.case_node.guard, depth + 1);
            }
            print_node("body", node->as.case_node.body, depth + 1);
            break;

        case AST_CASE_LITERAL:
            fputs("CASE_LITERAL ", stdout);
            print_literal(node);
            putchar('\n');
            break;

        case AST_CASE_TYPED:
            printf("CASE_TYPED %s", node->name);
            print_opt_type(node->type);
            putchar('\n');
            break;

        case AST_CASE_CLASS:
            printf("CASE_CLASS %s(", node->name);
            for (ast_t *f = node->as.class.fields; f != NULL; f = f->next) {
                fputs(f->name != NULL ? f->name : "?", stdout);
                if (f->next != NULL) {
                    fputs(", ", stdout);
                }
            }
            puts(")");
            break;

        case AST_CASE_SINK:
            puts("CASE_SINK");
            break;

        case AST_BINOP:
            printf("BINOP %s\n", op_name(node->as.binop.op));
            print_node("left", node->as.binop.left, depth + 1);
            print_node("right", node->as.binop.right, depth + 1);
            break;

        case AST_UNOP:
            printf("UNOP %s\n", op_name(node->as.unop.op));
            print_node("operand", node->as.unop.operand, depth + 1);
            break;

        case AST_CALL:
            printf("CALL %s\n", node->name);
            print_list("arg", node->as.call.args, depth + 1);
            break;

        case AST_MEMBER:
            printf("MEMBER %s\n", node->name);
            print_node("object", node->as.member.object, depth + 1);
            break;

        case AST_ID:
            printf("ID %s\n", node->name);
            break;

        case AST_LITERAL:
            fputs("LITERAL ", stdout);
            print_literal(node);
            putchar('\n');
            break;
    }
}

/* --nodes: every node of the tree printed by ast_print_node (stderr) */
static void dump_list(ast_t *list);

static void dump_nodes(ast_t *node)
{
    if (node == NULL) {
        return;
    }
    ast_print_node(node);

    switch (node->kind) {
        case AST_PROGRAM:   dump_list(node->as.program.defs); break;
        case AST_FUNC_DEF:  dump_list(node->as.func.params);
                            dump_nodes(node->as.func.body); break;
        case AST_CLASS_DEF: dump_list(node->as.class_def.params); break;
        case AST_BLOCK:     dump_list(node->as.block.stmts); break;
        case AST_VAL:
        case AST_VAR:
        case AST_ASSIGN:
        case AST_RETURN:    dump_nodes(node->as.ass.value); break;
        case AST_WHILE:     dump_nodes(node->as.loop.cond);
                            dump_nodes(node->as.loop.body); break;
        case AST_FOR:       dump_nodes(node->as.for_loop.from);
                            dump_nodes(node->as.for_loop.to);
                            dump_nodes(node->as.for_loop.step);
                            dump_list(node->as.for_loop.guards);
                            dump_nodes(node->as.for_loop.body); break;
        case AST_IF:        dump_nodes(node->as.if_node.cond);
                            dump_nodes(node->as.if_node.then_node);
                            dump_nodes(node->as.if_node.else_node); break;
        case AST_MATCH:     dump_nodes(node->as.match.value);
                            dump_list(node->as.match.cases); break;
        case AST_CASE:      dump_nodes(node->as.case_node.pattern);
                            dump_nodes(node->as.case_node.guard);
                            dump_nodes(node->as.case_node.body); break;
        case AST_BINOP:     dump_nodes(node->as.binop.left);
                            dump_nodes(node->as.binop.right); break;
        case AST_UNOP:      dump_nodes(node->as.unop.operand); break;
        case AST_CALL:      dump_list(node->as.call.args); break;
        case AST_MEMBER:    dump_nodes(node->as.member.object); break;
        case AST_CASE_CLASS: dump_list(node->as.class.fields); break;
        default:            break; // no children
    }
}

static void dump_list(ast_t *list)
{
    for (ast_t *n = list; n != NULL; n = n->next) {
        dump_nodes(n);
    }
}

/* root is global so the node dump also runs when the parser exits on error */
static ast_t root;

static void dump_at_exit(void)
{
    dump_nodes(&root);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    ast_init(&root);

    if (argc > 1 && strcmp(argv[1], "--nodes") == 0) {
        atexit(dump_at_exit);
    }

    n_prog(&root);

    print_node(NULL, &root, 0);

    return 0;   // root is freed by the OS, dump_at_exit may still need it
}
