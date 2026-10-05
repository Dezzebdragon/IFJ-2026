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
    state_t state = STATE_DEFAULT;
    token_t token;
    init_token(&token);

    int c;
    while(1) {
        c = getchar();
        switch(state) {
            case STATE_DEFAULT:
                switch (c) {
                    case EOF:
                        fill_token(&token, TOK_EOF, NULL, line, column, block);
                        return token;
                    case ' ':
                        if(column == block) // spaces at the beginning of the line -- block indentation 
                            block++;
                        column++;
                        // remain in DEFAULT state
                        break;
                    case '\n':
                        column++;
                        fill_token(&token, TOK_EOL, NULL, line, column, block);
                        column = 0;
                        block = 0;
                        line++;
                        return token;
                        // remain in DEFAULT state
                    
                    // single character tokens
                    case '(':
                        column++;
                        fill_token(&token, TOK_L_PARENTH, NULL, line, column, block);
                        return token;
                    case ')':
                        column++;
                        fill_token(&token, TOK_R_PARENTH, NULL, line, column, block);
                        return token;
                    case '[':
                        column++;
                        fill_token(&token, TOK_L_BRACKET, NULL, line, column, block);
                        return token;
                    case ']':
                        column++;
                        fill_token(&token, TOK_R_BRACKET, NULL, line, column, block);
                        return token;
                    case ':':
                        column++;
                        fill_token(&token, TOK_COLON, NULL, line, column, block);
                        return token;
                    case ';':
                        column++;
                        fill_token(&token, TOK_SEMICOLON, NULL, line, column, block);
                        return token;
                    case '*':
                        column++;
                        fill_token(&token, TOK_MULTIPLY, NULL, line, column, block);
                        return token;

                    // potentially double character tokes -- first part
                    case '=':
                        column++;
                        state = STATE_EQL_1;
                        break;
                    case '&':
                        column++;
                        state = STATE_AND_1;
                        break;
                    case '|':
                        column++;
                        state = STATE_OR_1;
                        break;

                }
                break;

            // potentially double character tokes -- second part
            case STATE_EQL_1:
                if(c == '=') {
                    column++;
                    fill_token(&token, TOK_EQUALS, NULL, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_ASSIGN, NULL, line, column, block);
                    return token;
                }
                // state returns to DEFAULT by calling function again 
                break;
            case STATE_AND_1:
                if(c == '&') {
                    column++;
                    fill_token(&token, TOK_AND_2, NULL, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_AND_1, NULL, line, column, block);
                    return token;
                }
            case STATE_OR_1:
                if(c == '&') {
                    column++;
                    fill_token(&token, TOK_OR_2, NULL, line, column, block);
                    return token;
                }
                else {
                    ungetc(c, stdin);
                    fill_token(&token, TOK_OR_1, NULL, line, column, block);
                    return token;
                }

        }
    }
    
    return token;
}