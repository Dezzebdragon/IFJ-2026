/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sym_tree.h"
#include "error.h"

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
    if(node_height(node->l_ptr) >= node_height(node->r_ptr)){
        max = node_height(node->l_ptr);
    } else{
        max = node_height(node->r_ptr);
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
        return node_height(node->l_ptr) - node_height(node->r_ptr);
    }
}
/**
 * @brief helper function for right rotation of the sym tree
 * @param y root of the subtree to rotate
 * @return new root of the subtree
 */
static tnode* right_rotate(tnode *y){
    tnode *x = y->l_ptr;
    y->l_ptr = x->r_ptr;
    x->r_ptr = y;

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
    tnode *x = y->r_ptr;
    y->r_ptr = x->l_ptr;
    x->l_ptr = y;

    update_height(y);
    update_height(x);
    return x;
}
/**
 * @brief does rotation in caso of disbalance sides of the sym tree
 * @param root_ptr root of the subtree
 * @return new root of the subtree
 */
static tnode* balancer(tnode *root_ptr){
    update_height(root_ptr);
    if(balance_factor(root_ptr) > 1){
        if(balance_factor(root_ptr->l_ptr) < 0){ //LR
            root_ptr->l_ptr = left_rotate(root_ptr->l_ptr);
            return right_rotate(root_ptr);
        } else{ //LL
            return right_rotate(root_ptr);
        }
    } else if(balance_factor(root_ptr) < -1){
        if(balance_factor(root_ptr->r_ptr) > 0){ //RL
            root_ptr->r_ptr = right_rotate(root_ptr->r_ptr);
            return left_rotate(root_ptr);
        }else{ // RR
            return left_rotate(root_ptr);
        }
    } else{
        return root_ptr;
    }
}

//creates new empty vv BVS (BST)
void sym_tree_init(tnode **root_ptr){
    *root_ptr = NULL;
}


tdata* sym_tree_search(tnode *root_ptr, char *k){
    if(root_ptr == NULL){
        return NULL;
    } else{
        if(strcmp(k, root_ptr->key) == 0){
            return &(root_ptr->data);
        } else{
            if(strcmp(k, root_ptr->key) < 0){
                return sym_tree_search(root_ptr->l_ptr, k);
            } else{
                return sym_tree_search(root_ptr->r_ptr, k);
            }
        }
    }
}

tnode* sym_create_node(char *k, tdata d){
    tnode *newPtr = malloc(sizeof(tnode));
    if(newPtr == NULL) {
        exit_error(ERR_INTERNAL, "Failed to allocate new sym_tree node.");
        return NULL; 
    }
    newPtr->key = malloc(sizeof(char) * (strlen(k) + 1));
    if(newPtr->key == NULL) {
        free(newPtr);
        exit_error(ERR_INTERNAL, "Failed to allocate new sym_tree node.");
        return NULL;
    }
    strcpy(newPtr->key, k);
    newPtr->data = d;
    newPtr->data.type = type_copy(d.type);
    if(newPtr->data.type == NULL 
    && d.type != NULL){
        free(newPtr->key);
        free(newPtr);
        exit_error(ERR_INTERNAL, "Failed to allocate new sym_tree node.");
        return NULL;
    }
    newPtr->height = 1;
    newPtr->l_ptr = NULL;
    newPtr->r_ptr = NULL;
    return newPtr;
}

tnode* sym_tree_insert(tnode *root_ptr, char *k, tdata d){
    if(root_ptr == NULL){
        return sym_create_node(k, d);
    } else{
        if(strcmp(k, root_ptr->key) < 0){
            root_ptr->l_ptr = sym_tree_insert(root_ptr->l_ptr, k, d);
        }else{
            if(strcmp(k, root_ptr->key) > 0){
                root_ptr->r_ptr = sym_tree_insert(root_ptr->r_ptr, k, d);
            } else{
                exit_error(ERR_INTERNAL, "Tried to insert into sym_tree with key value whitch already exists");
                return root_ptr;
            }
        }
    }
    return balancer(root_ptr);
}

tnode* sym_tree_min(tnode *root_ptr){
    if(root_ptr == NULL){
        return NULL;
    } else if(root_ptr->l_ptr == NULL){
        return root_ptr;
    } else{
        return sym_tree_min(root_ptr->l_ptr);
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

void sym_tree_dispose(tnode **root_ptr){
    if(*root_ptr == NULL){
        // emply tree
        } else {
            tnode *node = *root_ptr; // for better readability
            sym_tree_dispose(&node->l_ptr);
            sym_tree_dispose(&node->r_ptr);
            param_free(&node->data);
            type_free(node->data.type);
            free(node->key);
            free(node);
    *root_ptr = NULL;  
        }
}

bool tree_all_known(tnode *n){
    if (n == NULL){
        return true;
    }
    if (n->data.state == STATE_UNKNOWN){
        return false;
    }
    return tree_all_known(n->l_ptr) && tree_all_known(n->r_ptr);
}
