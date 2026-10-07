#include "lexer.h"

#include "stdio.h"

int main(void)
{
    token_t tokens[1024];
    int count = 0;

    do {
        tokens[count] = get_token();
        count++;
    } while(tokens[count-1].name != TOK_EOF);

    for(int i = 0; i < count; i++) {
        printf("name: %d line: %d column: %d block: %d\n", tokens[i].name, tokens[i].line, tokens[i].column, tokens[i].block);
        delete_token(tokens + i);
    }
}