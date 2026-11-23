/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/
#include "sym_type.h"
#include <stdlib.h>
#include <string.h>

// sym_tree_dispose will call this foo
void type_free(type_t *t){
    if(t == NULL){
        return;
    }
    union_elem *current = t->members;
    while(current != NULL){
        union_elem *next = current->next;   
        type_free(current->union_type);     
        free(current);                   
        current = next;             
    }

    free(t->class_name);                   
    free(t);
}

type_t *type_create(type_kind_t kind){
    type_t *new_type = malloc(sizeof(type_t));
    if(new_type == NULL){
        return NULL;
    }
    new_type->type_kind = kind;
    new_type->class_name = NULL;
    new_type->members = NULL;

    return new_type;
}

type_t *type_copy(type_t *t){
    if(t == NULL){
        return NULL;
    }
    type_t *copy_type = type_create(t->type_kind);
    if(t->class_name != NULL){
        char *copy_class =  malloc(sizeof(char) * (strlen(t->class_name) + 1));
        if(copy_class == NULL){
            return NULL;
        }
        strcpy (copy_class, t->class_name);
        copy_type->class_name = copy_class;
    }
    if(t->members != NULL){
        union_elem *src = t->members;
        union_elem *tail = NULL;
        // 
        while(src != NULL){
            union_elem *new_elem =  malloc(sizeof(union_elem));
            if(new_elem == NULL){
                type_free(copy_type);
                return NULL;
            }
            new_elem->union_type = type_copy(src->union_type);
            new_elem->next = NULL;

            if(tail == NULL){
                copy_type->members = new_elem; 
            } else{
                tail->next = new_elem;
            }
            tail = new_elem;
            src = src->next;
        }
    }
    return copy_type;
}

bool type_append(type_t *u, type_t *t){
    if(u == NULL || t == NULL){
        return false;
    }
    union_elem *new_elem = malloc(sizeof(union_elem));
    if(new_elem == NULL){
        return false;
    }
    new_elem->union_type = t;
    new_elem->next = NULL;

    union_elem **tail = &u->members;
    while(*tail != NULL){
        tail = &(*tail)->next;
    }
    *tail = new_elem;
    return true;
}
