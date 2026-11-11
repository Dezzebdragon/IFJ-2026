#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sym_tree.h"

/**
 * @brief returns height of the node
 * @param node pointer onto node
 * @return height of the node
 */
static int node_height(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node->height;
    }
}
/**
* @brief counts height of the tree
* @param pointer onto node
* @return void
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
/**
* @brief helper function for rotations, decides whitch side is deeper
* @param pointer onto node
* @return int (case of left is deeper returns - value),
* (case of right is deeper returns + value)
*  elsewhere returns 0
  */
static int balance_factor(tnode *node){
    if(node == NULL){
        return 0;
    } else{
        return node_height(node->lPtr) - node_height(node->rPtr);
    }
}
/**
 * @brief helper function for right rotation of the sym tree
 * @param y root of the subtree to rotate
 * @return new root of the subtree
 */
static tnode* right_rotate(tnode *y){
    tnode *x = y->lPtr;
    y->lPtr = x->rPtr;
    x->rPtr = y;

    update_height(y);
    update_height(x);
    return x;
}
/**
 * @brief helper function for left rotation of the sym tree
 * @param y root of the subtree to rotate
 * @return new root of the subtree
 */
static tnode* left_rotate(tnode *y){
    tnode *x = y->rPtr;
    y->rPtr = x->lPtr;
    x->lPtr = y;

    update_height(y);
    update_height(x);
    return x;
}
/**
 * @brief does rotation in caso of disbalance sides of the sym tree
 * @param rootPtr root of the subtree
 * @return new root of the subtree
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
    newPtr->key = malloc(sizeof(char) * (strlen(k) + 1));
    if(newPtr->key == NULL) {
        free(newPtr);
        return NULL; // error
    }
    strcpy(newPtr->key, k);
    newPtr->data = d;
    newPtr->data.type = type_copy(d.type);
    if(newPtr->data.type == NULL 
    && d.type != NULL){
        free(newPtr->key);
        free(newPtr);
        return NULL;
        // TO DO: call error
    }
    newPtr->height = 1;
    newPtr->lPtr = NULL;
    newPtr->rPtr = NULL;
    return newPtr;
}

tnode* sym_tree_insert(tnode *rootPtr, char *k, tdata d){
    if(rootPtr == NULL){
        return sym_create_node(k, d);
    } else{
        if(strcmp(k, rootPtr->key) < 0){
            rootPtr->lPtr = sym_tree_insert(rootPtr->lPtr, k, d);
        }else{
            if(strcmp(k, rootPtr->key) > 0){
                rootPtr->rPtr = sym_tree_insert(rootPtr->rPtr, k, d);
            } else{
                fprintf(stderr, "Dupicite value.\n");
                return rootPtr;
            }
        }
    }
    return balancer(rootPtr);
}

tnode* sym_tree_min(tnode *rootPtr){
    if(rootPtr == NULL){
        return NULL;
    } else if(rootPtr->lPtr == NULL){
        return rootPtr;
    } else{
        return sym_tree_min(rootPtr->lPtr);
    }
}
/**
 * @brief frees all parameters of the symbol (names, types and list elements)
 *        and sets the parameter list to empty
 * @param d pointer onto data of the symbol
 */
static void param_free(tdata *d){
    if(d == NULL){
        return;
    }
    param_elem *current = d->params.head_param;
    while(current != NULL){
        param_elem *next = current->next_param; 
        free(current->name);
        type_free(current->param_type);
        free(current);
        current = next;
    }
    d->params.head_param = NULL;
    d->params.num_of_params = 0;
}

void sym_tree_dispose(tnode **rootPtr){
    if(*rootPtr == NULL){
        // emply tree
        } else {
            tnode *node = *rootPtr; // for better readability
            sym_tree_dispose(&node->lPtr);
            sym_tree_dispose(&node->rPtr);
            param_free(&node->data);
            type_free(node->data.type);
            free(node->key);
            free(node);
    *rootPtr = NULL;  
        }
}
