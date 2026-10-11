#include "symtable.h"


static int node_height(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node->height;
    }
}

static void update_height(tnode *node){
    int max = 0;
    if(node_height(node->lPtr) >= node_height(node->rPtr)){
        max = node_height(node->lPtr);
    } else{
        max = node_height(node->rPtr);
    }
    node->height = max + 1;
}

static int balance_factor(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node_height(node->lPtr) - node_height(node->rPtr);
    }
}

static tnode* right_rotate(tnode *y){
    tnode *x = y->lPtr;
    y->lPtr = x->rPtr;
    x->rPtr = y;

    update_height(y);
    update_height(x);
    return x;
}

static tnode* left_rotate(tnode *y){
    tnode *x = y->rPtr;
    y->rPtr = x->lPtr;
    x->lPtr = y;

    update_height(y);
    update_height(x);
    return x;
}

static tnode* balancer(tnode *rootPtr){
    update_height(rootPtr);
    if(balance_factor(rootPtr) > 1){
        if(balance_factor(rootPtr->lPtr) < 0){ //LR
            rootPtr->lPtr = left_rotate(rootPtr->lPtr);
            return right_rotate(rootPtr);
        } else{ //LL
            return right_rotate(rootPtr);
        }
    } else if(balance_factor(rootPtr) < -1){
        if(balance_factor(rootPtr->rPtr) > 0){ //RL
            rootPtr->rPtr = right_rotate(rootPtr->rPtr);
            return left_rotate(rootPtr);
        }else{ // RR
            return left_rotate(rootPtr);
        }
    } else{
        return rootPtr;
    }
}

//Stack
static bool stack_is_empty(tstack *s);

/// @brief creates new empty vv BVS (BST)
/// @param rootPtr 
void sym_tree_init(tnode **rootPtr){
    *rootPtr = NULL;
}


tdata* sym_tree_search(tnode *rootPtr, char *k){
    if(rootPtr == NULL){
        return NULL;
    } else{
        if(strcmp(k, rootPtr->key) == 0){
            return &(rootPtr->data);
        } else{
            if(strcmp(k, rootPtr->key) < 0){
                return sym_tree_search(rootPtr->lPtr, k);
            } else{
                return sym_tree_search(rootPtr->rPtr, k);
            }
        }
    }
}

tnode* sym_create_node(char *k, tdata d){
    tnode *newPtr = malloc(sizeof(tnode));
    if(newPtr == NULL) {
        return NULL; // error
    }
    newPtr->data = d;
    newPtr->key = k;
    newPtr->height = 1;
    newPtr->lPtr = NULL;
    newPtr->rPtr = NULL;
    return newPtr;
    
}

tnode* sym_insert(tnode *rootPtr, char *k, tdata d){
    if(rootPtr == NULL){
        return sym_create_node(k, d);
    } else{
        if(strcmp(k, rootPtr->key) < 0){
            rootPtr->lPtr = sym_insert(rootPtr->lPtr, k, d);
        }else{
            if(strcmp(k, rootPtr->key) > 0){
                rootPtr->rPtr = sym_insert(rootPtr->rPtr, k, d);
            } else{
                fprintf(stderr, "Dupicite value.\n");
                return rootPtr;
            }
        }
    }
    return balancer(rootPtr);
}

tnode* sym_tree_min(tnode *rootPtr){
    if(rootPtr->lPtr == NULL){
        return rootPtr;
    } else{
        return sym_tree_min(rootPtr->lPtr);
    }
}

void sym_tree_dispose(tnode **rootPtr){
    if(*rootPtr == NULL){
        } else {
            tnode *node = *rootPtr; // for better readability
            sym_tree_dispose(&node->lPtr);
            sym_tree_dispose(&node->rPtr);
            free(node);
    *rootPtr = NULL;  
        }
}

// Stack
bool stack_is_empty(tstack *s){

}

void stack_init(tstack *s){
    s->top = 0;
    // s->data_arr[s->top] = sym_tree_init();
}

void stack_dispose(tstack *s){

}
void stack_push(tstack* s){

}

void stack_pop(tstack *s){

}

tnode** stack_top(tstack *s){

}