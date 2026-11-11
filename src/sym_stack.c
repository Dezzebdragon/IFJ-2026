#include <stdlib.h>
#include <stdio.h>
#include "sym_stack.h"

// Stack
static bool stack_is_empty(tstack *s){
    if(s->topElem == NULL){
        return true;
    } else{
        return false;
    }
}

void stack_init(tstack *s){
    s->topElem = NULL;
}

void stack_push(tstack* s){
    tnode *root;
    sym_tree_init(&root);
    
    tstackelem *newElem = malloc(sizeof(tstackelem));
    if(newElem == NULL) {
        return; // error
    }
    newElem->stack_elem_data = root;
    newElem->nextElem = s->topElem;
    s->topElem = newElem;
}

void stack_dispose(tstack *s){
    while (stack_is_empty(s) != true){
        tstackelem *popStackElem = s->topElem;
        tnode *top_root = popStackElem->stack_elem_data;
        sym_tree_dispose(&top_root);
        s->topElem = popStackElem->nextElem;
        free(popStackElem);
    }
}

void stack_pop(tstack *s){
    if(s->topElem == NULL){
            // call Error function
            fprintf(stderr, "Stack is either empty or there only one element in it. \n");
            return;
        }
        tstackelem *popStackElem = s->topElem;
        tnode *top_root = popStackElem->stack_elem_data;
        sym_tree_dispose(&top_root);
        s->topElem = popStackElem->nextElem;
        free(popStackElem);
}

tnode** stack_top(tstack *s){
    if(stack_is_empty(s) == false){
        return &(s->topElem->stack_elem_data);
    }
    fprintf(stderr, "Stack is empty ! \n");
    return NULL;
}

tdata* stack_search(tstack *s, char *k){
    tnode *top_root;
    tdata *current_data;
    tstackelem *current_stack_elem = s->topElem;

    while (current_stack_elem != NULL){
        top_root = current_stack_elem->stack_elem_data;
        
        current_data = sym_tree_search(top_root, k);
        if(current_data != NULL){
            return current_data;
        }
        current_stack_elem = current_stack_elem->nextElem;
    }
    return NULL;
}

tdata* stack_search_global(tstack *s, char *k){
    if(s == NULL || s->topElem == NULL){
        return NULL;
    }
    tstackelem *current_stack_elem = s->topElem;
    while(current_stack_elem->nextElem != NULL){
        current_stack_elem = current_stack_elem->nextElem;
    }
    return sym_tree_search(current_stack_elem->stack_elem_data, k);
}

int stack_depth(tstack *s){
    tstackelem *tmp = s->topElem;
    int height = 0;

    while(tmp != NULL){
        tmp = tmp->nextElem;
        height++;
    }
    return height;
}