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

void stack_push(stack *s, Symbols d){
    stack_el *new_el = malloc(sizeof(stack_el));
    if(new_el == NULL){
        // error message
        return;
    }
    new_el->data = d;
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

Symbols stack_top(stack *s){
    if(!stack_is_empty(s)){
        return s->top->data;
    }
    // TO DO: handle errors
    return id_error;
}

Symbols first_term(stack *s){
        stack_el *tmp = s->top;
        while(tmp != NULL){
            if(tmp->data <= id_dollar){
                return tmp->data;
            }
            tmp = tmp->next;
        }
        return id_error;
}