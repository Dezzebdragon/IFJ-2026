/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#include "sym_table.h"
#include <stdio.h> 
#include <stdlib.h>
#include <string.h>

void sym_init(tstack *s){
    stack_init(s);
    sym_table_begin(s);
}

bool sym_insert(tstack *s, char *k, tdata d){
    if(s->topElem != NULL){
        s->topElem->stack_elem_data = sym_tree_insert(s->topElem->stack_elem_data, k, d);
        return true;
    } else{
        fprintf(stderr, "Error 99"); // todo error foo
        return false;
    }
}

bool sym_block_in(tstack *s){
    return stack_push(s);
}

bool sym_block_out(tstack *s){
    return stack_pop(s);
}

int sym_block_depth(tstack *s){
    return stack_depth(s);
}

tdata* sym_search_block(tstack *s, char *k){
    return stack_search_block(s, k);
}

tdata* sym_search(tstack *s, char *k){
    return stack_search(s, k);
}

void sym_dispose(tstack *s){
    stack_dispose(s);
}

void sym_table_begin(tstack *s){
    // TO DO: inserts everything what needs to be set on general tree
    // sym_insert(s, k, d); ...
    stack_push(s);
}

bool sym_add_param(tdata *d, char *par_name, type_t *par_type){
    param_elem *new_param = malloc(sizeof(param_elem));
    if(new_param == NULL){
        return false;
    }
    new_param->name = malloc(strlen(par_name)+1);
    if(new_param->name == NULL){
        free(new_param);
        return false;
    }
    strcpy(new_param->name, par_name);
    new_param->param_type = type_copy(par_type);
    new_param->next_param = NULL;
    d->params.num_of_params++; // increments num of params
    if(d->params.head_param == NULL){
        d->params.head_param = new_param;
        return true;
    } else{
        param_elem *currnet_param = d->params.head_param;
        while(currnet_param->next_param != NULL){
            currnet_param = currnet_param->next_param;
        }
        currnet_param->next_param = new_param;
        return true;
    }
    return false;
}

tdata* sym_search_global(tstack *s, char *k){
    return stack_search_global(s, k);
}

bool sym_insert_global(tstack *s, char *k, tdata d){
    return stack_insert_global(s, k, d);
}

bool sym_check_global(tstack *s){
    if (s == NULL || s->topElem == NULL){
        return true;
    }
    tstackelem *e = s->topElem;
    while (e->nextElem != NULL){
        e = e->nextElem;
    }
    return tree_all_known(e->stack_elem_data);
}

tdata* sym_search_until(tstack *s, char *k, int until){
    if(s == NULL){
        return NULL;
    }

    //depth of top block
    int level = stack_depth(s);
    tstackelem *current_stack_elem = s->topElem;

    //only blocks above until
    while(current_stack_elem != NULL && level > until){
        tdata *current_data = sym_tree_search(current_stack_elem->stack_elem_data, k);
        if(current_data != NULL){
            return current_data;
        }
        current_stack_elem = current_stack_elem->nextElem;
        level--;
    }
    return NULL;
}