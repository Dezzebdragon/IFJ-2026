#include "symtable.h"

/*
@brief returns height of the node
@param pointer onto node
@return height of the node
*/
static int node_height(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node->height;
    }
}
/*
@brief counts height of the tree
@param pointer onto node
@return void
*/
static void update_height(tnode *node){
    int max = 0;
    if(node_height(node->lPtr) >= node_height(node->rPtr)){
        max = node_height(node->lPtr);
    } else{
        max = node_height(node->rPtr);
    }
    node->height = max + 1;
}
/*
@brief helper function for rotations, decides whitch side is deeper
@param pointer onto node
return int (case of left is deeper returns - value),
 (case of right is deeper returns + value)
  elsewhere returns 0
  */
static int balance_factor(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node_height(node->lPtr) - node_height(node->rPtr);
    }
}
/*
@brief helper function for right rotation of the sym tree
*/
static tnode* right_rotate(tnode *y){
    tnode *x = y->lPtr;
    y->lPtr = x->rPtr;
    x->rPtr = y;

    update_height(y);
    update_height(x);
    return x;
}
/*
@brief helper function for left rotation of the sym tree
*/
static tnode* left_rotate(tnode *y){
    tnode *x = y->rPtr;
    y->rPtr = x->lPtr;
    x->lPtr = y;

    update_height(y);
    update_height(x);
    return x;
}
/*
@brief does rotation in caso of disbalance sides of the sym tree
*/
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
// TO DO write this fction
static bool stack_is_empty(tstack *s);

//creates new empty vv BVS (BST)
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
    if(s->top < 0){
        return true;
    } else{
        return false;
    }
}

void stack_init(tstack *s){
    tnode *root;
    sym_tree_init(&root);
    
    s->data_arr[0] = root;
    s->top = 0;
}

void stack_push(tstack* s){
    if((s->top+1) >= SMAX){
        // call Error function
        return;
    }
    s->top++;
    tnode *root;
    sym_tree_init(&root);
    s->data_arr[s->top] = root;
}

void stack_dispose(tstack *s){
    tnode *top_root;

    while (stack_is_empty(s) != true){
        top_root = s->data_arr[s->top];
        sym_tree_dispose(&top_root);
        s->data_arr[s->top] = NULL;
        s->top--;
    }
}

void stack_pop(tstack *s){
    if((s->top) <= 0){
            // call Error function
            return;
        }
        tnode *top_root = s->data_arr[s->top];
        sym_tree_dispose(&top_root);
        s->data_arr[s->top] = NULL;
        s->top--;
}

tnode** stack_top(tstack *s){
    return &(s->data_arr[s->top]);
}

tdata* stack_search(tstack *s, char *k){
    tnode *top_root;
    tdata *current_data;
    int depth = s->top; // depth in the code (v ako odseku sme)

    while (depth >= 0){
        top_root = s->data_arr[depth];
        
        current_data = sym_tree_search(top_root, k);
        if(current_data != NULL){
            return current_data;
        }
        depth--;
    }
    return NULL;
}
