/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "list.h"

void dll_init (dll_t *l)
{
    l->act = NULL;
    l->first = NULL;
    l->last = NULL;
}

bool dll_insert_first (dll_t *l, token_t t)
{    
    dll_e *new_elem = malloc(sizeof(dll_e)); // or sizeof(*new_elem)
    if(new_elem == NULL) {
        fprintf(stderr, "error during alocation \n");
        exit(EXIT_FAILURE);  // out of memory, let the caller handle it (e.g. exit with code 99)
    }
    
    new_elem->t = t;
    new_elem->next = l->first;
    new_elem->prev = NULL;

    if(l->first != NULL) {
        l->first->prev = new_elem;   // list was not empty
    } else {
        l->last = new_elem;        // list was empty
    }
    l->first = new_elem;

    return true;
}

void dll_first(dll_t *l){
    l->act = l->first;
}

void dll_last(dll_t *l){
    l->act = l->last;
}

bool dll_active(dll_t *l){
    return l->act != NULL;
}

token_t dll_get_value(dll_t *l){
    if (dll_active(l))
    {
        return (l->act->t);
    }else{
      fprintf(stderr, "dll: the list is empty \n");
        exit(EXIT_FAILURE);  //99
    }
}

void dll_set_value(dll_t *l, token_t t){
    if (dll_active(l)){
        l->act->t = t;
    }
}

token_t dll_get_first(dll_t *l){
    if (l->first != NULL){
        return l->first->t;
    }else{
        fprintf(stderr, "dll: the list is empty \n");
        exit(EXIT_FAILURE);  //99
    }
    
}

void dll_next(dll_t *l){
    l->act = l->act->next;
}

void dll_prev(dll_t *l){
    l->act = l->act->prev;
}