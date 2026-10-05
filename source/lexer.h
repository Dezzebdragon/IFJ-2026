#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    STATE_DEFAULT,
    STATE_EQL_1,
    STATE_AND_1,
    STATE_OR_1,

} state_t; // mealy finite state machine

typedef enum {
    TOK_EOF,
    TOK_EOL, // '\n'
    TOK_L_PARENTH, // '('
    TOK_R_PARENTH, // ')'
    TOK_L_BRACKET, // '['
    TOK_R_BRACKET, // ']'
    TOK_ASSIGN, // '='
    TOK_EQUALS, // '=='
    TOK_COLON, // ':'
    TOK_SEMICOLON, // ';'
    TOK_AND_1, // '&'
    TOK_AND_2, // '&&'
    TOK_OR_1, // '|'
    TOK_OR_2, // '||'
    TOK_MULTIPLY, // '*'
    
} tok_name_t;

typedef struct {
    tok_name_t name;
    char *value;
    unsigned line;
    unsigned column;
    unsigned block;
} token_t;

token_t get_token();
void init_token(token_t *token);
void delete_token(token_t *token);

#endif
