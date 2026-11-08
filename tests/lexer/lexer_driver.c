/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)

Black-box test driver for the lexer module.
Reads IFJ26 source from stdin, calls get_token() until EOF and prints
one token per line on stdout in a position-independent format:
    <lexeme>             operators / punctuation, e.g. "(", "==", ".*"
    KEYWORD <name>       e.g. "KEYWORD def"
    ID <name>            e.g. "ID foo"
    BOOL true|false
    INT <value>          decimal (%d)
    DOUBLE <value>       hex float (%a), same form as IFJcode26 float@
    STRING "<escaped>"   \n \t \r \\ \" re-escaped, other non-printables \xHH
    EOL_IN | EOL_SAME | EOL_OUT | EOF
On TOK_ERROR it prints "ERROR" and exits with code 1 (lexical error).
*/

#include "lexer.h"

#include <stdio.h>
#include <stdlib.h>

extern const char *const keyword_names[];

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

static const char *simple_name(tok_name_t n)
{
    switch (n) {
        case TOK_EOL_IN:           return "EOL_IN";
        case TOK_EOL_SAME:         return "EOL_SAME";
        case TOK_EOL_OUT:          return "EOL_OUT";
        case TOK_EOF:              return "EOF";
        case TOK_EOL:              return "EOL";
        case TOK_L_PARENTH:        return "(";
        case TOK_R_PARENTH:        return ")";
        case TOK_L_BRACKET:        return "[";
        case TOK_R_BRACKET:        return "]";
        case TOK_ASSIGN:           return "=";
        case TOK_EQUALS:           return "==";
        case TOK_COLON:            return ":";
        case TOK_SEMICOLON:        return ";";
        case TOK_AND:              return "&&";
        case TOK_OR_1:             return "|";
        case TOK_OR_2:             return "||";
        case TOK_STAR:             return "*";
        case TOK_UNIT:             return "()";
        case TOK_LESS:             return "<";
        case TOK_GREATER:          return ">";
        case TOK_LESS_EQ:          return "<=";
        case TOK_GREATER_EQ:       return ">=";
        case TOK_NOT:              return "!";
        case TOK_NOT_EQ:           return "!=";
        case TOK_LEFT_ARROW:       return "<-";
        case TOK_PLUS:             return "+";
        case TOK_CONCAT:           return "++";
        case TOK_MINUS:            return "-";
        case TOK_DIV:              return "/";
        case TOK_UNDERSCORE:       return "_";
        case TOK_COMMA:            return ",";
        case TOK_ATMAIN:           return "@main";
        case TOK_RIGHT_FAT__ARROW: return "=>";
        case TOK_DOT:              return ".";
        case TOK_DOT_STAR:         return ".*";
        default:                   return NULL;
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    while (1) {
        token_t t = get_token();

        switch (t.name) {
            case TOK_ERROR:
                puts("ERROR");
                return 1;
            case TOK_KEYWORD:
                printf("KEYWORD %s\n", keyword_names[t.value.k]);
                break;
            case TOK_ID:
                printf("ID %s\n", t.value.s.data != NULL ? t.value.s.data : "");
                break;
            case TOK_BOOL:
                printf("BOOL %s\n", t.value.i ? "true" : "false");
                break;
            case TOK_INT_LIT:
                printf("INT %d\n", t.value.i);
                break;
            case TOK_DOUBLE_LIT:
                printf("DOUBLE %a\n", t.value.d);
                break;
            case TOK_STRING_LIT:
                fputs("STRING ", stdout);
                print_string(t.value.s.data);
                putchar('\n');
                break;
            default: {
                const char *name = simple_name(t.name);
                if (name != NULL) {
                    puts(name);
                } else {
                    printf("UNKNOWN(%d)\n", (int)t.name);
                }
            }
        }

        tok_name_t name = t.name;
        delete_token(&t);
        if (name == TOK_EOF) {
            break;
        }
    }
    return 0;
}
