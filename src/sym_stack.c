/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#include "sym_stack.h"
#include <stdio.h> 
#include <stdlib.h>
#include "error.h"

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

bool stack_push(tstack* s){
    tnode *root;
    sym_tree_init(&root);
    
    tstackelem *newElem = malloc(sizeof(tstackelem));
    if(newElem == NULL) {
        exit_error(ERR_INTERNAL, "Failed to allocate new stack element.");
        return false; 
    }
    newElem->stack_elem_data = root;
    newElem->nextElem = s->topElem;
    s->topElem = newElem;
    return true;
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

bool stack_pop(tstack *s){
    if(s->topElem == NULL){
            return false;
        }
        tstackelem *popStackElem = s->topElem;
        tnode *top_root = popStackElem->stack_elem_data;
        sym_tree_dispose(&top_root);
        s->topElem = popStackElem->nextElem;
        free(popStackElem);
        return true;
}

tnode** stack_top(tstack *s){
    if(stack_is_empty(s) == false){
        return &(s->topElem->stack_elem_data);
    }
    exit_error(ERR_INTERNAL, "Stack top operation onto an empty stack is forbiden.");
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

tdata* stack_search_block(tstack *s, char *k){
    if(s == NULL || s->topElem == NULL){
        return NULL;
    }
    return sym_tree_search(s->topElem->stack_elem_data, k);
}

bool stack_insert_global(tstack *s, char *k, tdata d){
    if(s == NULL || s->topElem == NULL){
        return false;
    }
    tstackelem *current_stack_elem = s->topElem;
    while(current_stack_elem->nextElem != NULL){
        current_stack_elem = current_stack_elem->nextElem;
    }
    // if there already is elem with k value return false (duplicite value)
    if(sym_tree_search(current_stack_elem->stack_elem_data, k) != NULL){
        return false;
    }
    // inserts new elem
    current_stack_elem->stack_elem_data = sym_tree_insert(current_stack_elem->stack_elem_data , k, d);
    return true;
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