/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#include "stack_precedence.h"
#include <stdlib.h>
#include "error.h"

void prec_stack_init(stack *s){
    s->top = NULL;
}

bool prec_stack_is_empty(stack *s){
    if(s->top == NULL){
        return true;
    }
    return false;
}

void prec_stack_dispose(stack *s){
    while (!prec_stack_is_empty(s)){
        if ( s->top->node == NULL)
        {
             delete_token(&s->top->token);
        }
        prec_stack_pop(s);
    }
}

void prec_stack_push(stack *s, Symbols symbol, token_t token){
    stack_el *new_el = malloc(sizeof(stack_el));
    if(new_el == NULL){
        exit_error(ERR_INTERNAL, "Failed to malloc element while pushing onto stack.");
        return;
    }
    new_el->symbol = symbol;
    new_el->token = token;
    new_el->node = NULL;
    new_el->next = s->top;
    s->top = new_el;
}

void prec_stack_pop(stack *s){
    if(!prec_stack_is_empty(s)){
        stack_el *newTop = s->top->next;
        free(s->top);
        s->top = newTop;
    }
}

Symbols prec_stack_top_symbol(stack *s){
    if(!prec_stack_is_empty(s)){
        return s->top->symbol;
    }
    exit_error(ERR_INTERNAL, "Stack top operation onto the empty stack is forbiden.");
    return id_error;
}

token_t prec_stack_top_token(stack *s){
    if(!prec_stack_is_empty(s)){
        return s->top->token;
    }
    token_t error_token = {0};
    error_token.name = TOK_ERROR;
    exit_error(ERR_INTERNAL, "Stack top operation onto the empty stack is forbiden.");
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

void prec_stack_push_node(stack *s, Symbols symbol, token_t token, ast_t *node){
    prec_stack_push(s, symbol, token);
    if(s->top != NULL){
        s->top->node = node;
    }
}

ast_t *prec_stack_top_node(stack *s){
    if(!prec_stack_is_empty(s)){
        return s->top->node;
    }
    return NULL;
}