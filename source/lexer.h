#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    NEWLINE,
    INLINE,

} state_t; // mealy finite state machine

typedef enum {
    EOF,
    LPARENT,
    RPARENT,
    
} token_t;

typedef struct {
    token_t type;
    char *value;
    unsigned block;
    unsigned line;
    unsigned column;
} token_t;

token_t get_token();
void init_token(token_t *token);
void delete_token(token_t *token);

#endif
