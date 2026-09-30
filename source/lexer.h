#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    DEFAULT,
    EQL_1,

} state_t; // mealy finite state machine

typedef enum {
    EOF_TOK,
    EOL_TOK,
    L_PARENTH,
    R_PARENTH,
    L_BRACKET,
    R_BRACKET,
    ASSIGN,
    EQUALS,
    
} tok_name_t;

typedef struct {
    tok_name_t name;
    char *value;
    unsigned block;
    unsigned line;
    unsigned column;
} token_t;

token_t get_token();
void init_token(token_t *token);
void delete_token(token_t *token);

#endif
