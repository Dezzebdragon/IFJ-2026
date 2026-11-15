/*
Project: IFJ/IAL interpret
Author: Igor Lettrich xlettri00
*/
#include "precedence_table.h"

void stack_init(stack *s){
    s->top = NULL;
}

bool stack_is_empty(stack *s){
    if(s->top == NULL){
        return true;
    }
    return false;
}

void stack_dispose(stack *s){
    while (!stack_is_empty(s)){
        stack_pop(s);
    }
}

void stack_push(stack *s, Symbols symbol, token_t token){
    stack_el *new_el = malloc(sizeof(stack_el));
    if(new_el == NULL){
        // error message
        return;
    }
    new_el->symbol = symbol;
    new_el->token = token;
    new_el->next = s->top;
    s->top = new_el;
}

void stack_pop(stack *s){
    if(!stack_is_empty(s)){
        stack_el *newTop = s->top->next;
        free(s->top);
        s->top = newTop;
    }
}

Symbols stack_top_symbol(stack *s){
    if(!stack_is_empty(s)){
        return s->top->symbol;
    }
    // TO DO: handle errors
    return id_error;
}

token_t stack_top_token(stack *s){
    if(!stack_is_empty(s)){
        return s->top->token;
    }
    // TO DO: handle errors
    token_t error_token;
    error_token.name = TOK_ERROR;
    return error_token;
}

Symbols first_term(stack *s){
        stack_el *tmp = s->top;
        while(tmp != NULL){
            if(tmp->symbol <= id_dollar){
                return tmp->symbol;
            }
            tmp = tmp->next;
        }
        return id_error;
}