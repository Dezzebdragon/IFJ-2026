#include "lexer.h"

void init_token(token_t *token)
{
    *token->value = NULL;
}

void delete_token(token_t *token)
{
    free(token->value);
    token->value = NULL;
}

token_t get_token()
{
    static unsigned line = 0;
    static unsigned column = 0;
    static unsigned block = 0;
    static state_t state = NEWLINE;
    token_t token;
    init_token(&token);

    int c;
    c = getc();
    switch (c)
    {
        case EOF:
            token.type = EOF;
            token.line = line;
            token.column = column;
            token.block = block;
            break;



    }

    
    return token;
}