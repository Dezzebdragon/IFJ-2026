/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "parser.h"
#include "lexer.h"
#include "list.h"


#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>

static const char *const tok_type_names[] = {
    [TOK_ERROR] = "TOK_ERROR",
    [TOK_EOF] = "TOK_EOF",
    [TOK_EOL] = "TOK_EOL",
    [TOK_L_PARENTH] = "TOK_L_PARENTH",
    [TOK_R_PARENTH] = "TOK_R_PARENTH",
    [TOK_L_BRACKET] = "TOK_L_BRACKET",
    [TOK_R_BRACKET] = "TOK_R_BRACKET",
    [TOK_ASSIGN] = "TOK_ASSIGN",
    [TOK_EQUALS] = "TOK_EQUALS",
    [TOK_COLON] = "TOK_COLON",
    [TOK_SEMICOLON] = "TOK_SEMICOLON",
    [TOK_AND] = "TOK_AND",
    [TOK_OR_1] = "TOK_OR_1",
    [TOK_OR_2] = "TOK_OR_2",
    [TOK_STAR] = "TOK_STAR",
    [TOK_UNIT] = "TOK_UNIT",
    [TOK_LESS] = "TOK_LESS",
    [TOK_GREATER] = "TOK_GREATER",
    [TOK_LESS_EQ] = "TOK_LESS_EQ",
    [TOK_GREATER_EQ] = "TOK_GREATER_EQ",
    [TOK_NOT] = "TOK_NOT",
    [TOK_NOT_EQ] = "TOK_NOT_EQ",
    [TOK_LEFT_ARROW] = "TOK_LEFT_ARROW",
    [TOK_PLUS] = "TOK_PLUS",
    [TOK_CONCAT] = "TOK_CONCAT",
    [TOK_MINUS] = "TOK_MINUS",
    [TOK_DIV] = "TOK_DIV",
    [TOK_UNDERSCORE] = "TOK_UNDERSCORE",
    [TOK_ID] = "TOK_ID",
    [TOK_STRING_LIT] = "TOK_STRING_LIT",
    [TOK_INT_LIT] = "TOK_INT_LIT",
    [TOK_DOUBLE_LIT] = "TOK_DOUBLE_LIT",
};

void printT(token_t t){
    printf("block: %u\n", t.block);
    printf("col  : %u\n", t.column);
    printf("lin  : %u\n", t.line);
    printf("name : %s\n", tok_type_names[t.name]);

    // value is a union, print the member that matches the token type
    switch (t.name) {
        case TOK_ID:
        case TOK_STRING_LIT:
            printf("val  : %s\n", t.value.s.data ? t.value.s.data : "");
            break;
        case TOK_INT_LIT:
        case TOK_ERROR:
            printf("val  : %d\n", t.value.i);
            break;
        case TOK_DOUBLE_LIT:
            printf("val  : %g\n", t.value.d);
            break;
        default:
            printf("val  : -\n");
            break;
    }
    printf("\n");
}

void printL(dll_t l){
    dll_e *e = l.first;
    while (1)
    {
        printT(e->t);
        if (e->next != NULL)
        {
            e = e->next;
        }else {

            return;
        }
    }
}

/*

static void error(token_t t, int code){
    fprintf(stderr, "error %d (%s)", code, err_kind(code));
    fprintf(stderr, " at %d:%d", t.line, t.column);
    exit(code);
}
*/
