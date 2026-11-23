/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Igor Lettrich (xlettri00)
*/
#ifndef SYM_TABLE_H
#define SYM_TABLE_H

#include "sym_stack.h"

/**
 * @brief Initializes a new symbol table.
 *
 * Creates an empty stack and calls sym_table_begin(), which opens
 * the global block.
 *
 * @param s Pointer to the symbol table to initialize.
 */
void sym_init(tstack *s);
/**
 * @brief Inserts a new symbol into the current (top) block.
 *
 * @param s Pointer to the symbol table.
 * @param k Name of the symbol (key).
 * @param d Data of the symbol.
 * @return true if there was an open block to insert into,
 *         false if the table has no open block.
 */
bool sym_insert(tstack *s, char *k, tdata d);
/**
 * @brief Opens a new block (scope).
 *
 * @param s Pointer to the symbol table.
 * @return false if there was an unsucceful malloc, true in case of success 
 */
bool sym_block_in(tstack *s);
/**
 * @brief Closes the current (top) block.
 *
 * @param s Pointer to the symbol table.
 * @return false if there was an empty stack, true elsewhere 
 */
bool sym_block_out(tstack *s);
/**
 * @brief Returns the number of open blocks.
 *
 * @param s Pointer to the symbol table.
 * @return Number of blocks on the stack.
 */
int sym_block_depth(tstack *s);

tdata* sym_search_block(tstack *s, char *k);

/**
 * @brief Searches for a symbol in all scopes of blocks. From top to bottom (global)
 *
 * @param s Pointer to the symbol table.
 * @param k Name of the symbol.
 * @return Pointer to the data of the found symbol, NULL if the symbol does not exist.
 */
tdata* sym_search(tstack *s, char *k);
/**
 * @brief Frees the whole symbol table.
 *
 * @param s Pointer to the symbol table.
 */
void sym_dispose(tstack *s);
/**
 * @brief Opens the global block.
 *
 * Called by sym_init(). Built-in functions will be inserted into
 * the global block here.
 *
 * @param s Pointer to the symbol table.
 */
void sym_table_begin(tstack *s);
/**
 * @brief Appends a parameter to a function (or an attribute to a case class).
 *
 * @param d        Pointer to the data of the function 
 * @param par_name Name of the parameter.
 * @param par_type Type of the parameter.
 * @return true if the parameter was added, false if memory allocation failed.
 */
bool sym_add_param(tdata *d, char *par_name, type_t *par_type);
/**
 * @brief Searches for a symbol in the global block only.
 *
 * @param s Pointer to the symbol table.
 * @param k Name of the symbol.
 * @return Pointer to the data of the found symbol, or NULL if not found.
 */
tdata* sym_search_global(tstack *s, char *k);

bool sym_insert_global(tstack *s, char *k, tdata d);

/**
 * @brief Checks that no global symbol is left in STATE_UNKNOWN
 * @param s Pointer to the symbol table.
 * @return true if every global symbol is defined, false otherwise.
 */
bool sym_check_global(tstack *s);

/**
 * @brief Searches for a key only in blocks above given depth (from top down).
 *
 * Blocks at depth <= until are not searched (global block has depth 1).
 * Used by semantic to search only blocks of current function.
 *
 * @param s Pointer to the stack.
 * @param k Key to search for.
 * @param until Depth of the last block that is NOT searched.
 * @return Pointer to the data of the found symbol, or NULL if not found.
 */
tdata* sym_search_until(tstack *s, char *k, int until);
#endif