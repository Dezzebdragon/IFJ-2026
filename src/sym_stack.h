/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/
#ifndef SYM_STACK_H
#define SYM_STACK_H

#include "sym_tree.h"

/**
 * @brief One element of the stack = one block (scope).
 */
typedef struct TStackElem
{
    tnode *stack_elem_data;
    struct TStackElem *nextElem;
} tstackelem;
/**
 * @brief Stack of blocks.
 */
typedef struct TStack
{
    tstackelem *topElem;
} tstack;


/**
 * @brief Initializes an empty stack.
 *
 * @param s Pointer to the stack.
 */
void stack_init(tstack *s);
/**
 * @brief Frees the whole stack with all trees and data in it.
 * @param s Pointer to the stack.
 */
void stack_dispose(tstack *s);
/**
 * @brief Pushes a new empty tree (block) onto the stack.
 *
 * Unsuccessful allocation will be handled by an error function.
 *
 * @param s Pointer to the stack.
 * @return false malloc was unsuccesful, else returns true
 */
bool stack_push(tstack* s);
/**
 * @brief Removes the top tree (block) from the stack.
 *
 * Frees all symbols of the removed block. If the stack is empty,
 * an error is reported and nothing is removed.
 *
 * @param s Pointer to the stack.
 * @return false if stack empty before pop, else returns true
 *         
 */
bool stack_pop(tstack *s);
/**
 * @brief Returns the address of the root of the top tree.
 *
 * @param s Pointer to the stack.
 * @return Address of the root pointer of the top tree,
 *         or NULL if the stack is empty.
 */
tnode** stack_top(tstack *s);
/**
 * @brief Searches for a key in all blocks of the stack.
 *
 * Blocks are searched from the top to the bottom, so a symbol in
 * an inner block shadows a symbol with the same name in an outer block.
 *
 * @param s Pointer to the stack.
 * @param k Key to search for.
 * @return Pointer to the data of the found symbol, or NULL if not found.
 */
tdata* stack_search(tstack *s, char *k);
/**
 * @brief Searches for a key in the bottom (global) block only.
 *
 * @param s Pointer to the stack.
 * @param k Key to search for.
 * @return Pointer to the data of the found symbol, or NULL if not found
 *         or if the stack is empty.
 */
tdata* stack_search_global(tstack *s, char *k);

/**
 * @brief Inserts a symbol into the bottom (global) block.
 *
 * @param s Pointer to the stack.
 * @param k Key of the symbol to insert.
 * @param d Data to associate with the key.
 * @return true on success, false if the stack is empty or allocation fails.
 */
bool stack_insert_global(tstack *s, char *k, tdata d);

/**
 * @brief Searches for a key in the top (current) block only.
 *
 * @param s Pointer to the stack.
 * @param k Key to search for.
 * @return Pointer to the data of the found symbol, or NULL if not found.
 */
tdata* stack_search_block(tstack *s, char *k);

/**
 * @brief Counts the number of blocks on the stack.
 *
 * @param s Pointer to the stack.
 * @return Number of elements in the stack (0 if empty).
 */
int stack_depth(tstack *s);
#endif