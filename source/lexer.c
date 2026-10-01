#include "lexer.h"

#include "stdio.h"
#include "stdlib.h"

void init_token(token_t *token)
{
    token->value = NULL;
}

void delete_token(token_t *token)
{
    free(token->value);
    token->value = NULL;
}

void fill_token(token_t *t, tok_name_t n, char *v, unsigned l, unsigned c, unsigned b)
{
    t->name = n;
    t->value = v;
    t->line = l;
    t->column = c;
    t->block = b;
}

token_t get_token()
{
    static unsigned line = 1;
    static unsigned column = 0;
    static unsigned block = 0;
    state_t state = DEFAULT;
    token_t token;
    init_token(&token);

    int c;
    while(1) {
        c = getchar();
        switch(state) {
            case DEFAULT:
                switch (c) {
                    case EOF:
                        fill_token(&token, EOF_TOK, NULL, line, column, block);
                        return token;
                    case ' ':
                        if(column == block) // spaces at the beginning of the line -- block indentation 
                            block++;
                        column++;
                        // remain in DEFAULT state
                        break;
                    case '\n':
                        column++;
                        fill_token(&token, EOL_TOK, NULL, line, column, block);
                        column = 0;
                        block = 0;
                        line++;
                        return token;
                        // remain in DEFAULT state
                    
                    // single character tokens
                    case '(':
                        column++;
                        fill_token(&token, L_PARENTH, NULL, line, column, block);
                        return token;
                    case ')':
                        column++;
                        fill_token(&token, R_PARENTH, NULL, line, column, block);
                        return token;
                    case '[':
                        column++;
                        fill_token(&token, L_BRACKET, NULL, line, column, block);
                        return token;
                    case ']':
                        column++;
                        fill_token(&token, R_BRACKET, NULL, line, column, block);
                        return token;

                    // potentially double character tokes -- first part
                    case '=':
                        column++;
                        state = EQL_1;
                        break;

                }
                break;

            // potentially double character tokes -- second part
            case EQL_1:
                if(c == '=') {
                    column++;
                    fill_token(&token, EQUALS, NULL, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, ASSIGN, NULL, line, column, block);
                    return token;
                }
                // state returns to DEFAULT by calling function again 
                break;

        }
    }
    
    return token;
}