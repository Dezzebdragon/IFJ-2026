/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "lexer.h"


/**
 * @brief data structure list element.
 */
typedef struct dll_e{
    token_t t;
    struct dll_e *next;
    struct dll_e *prev;
} dll_e;

/**
 * @brief data structure double linked list.
 */
typedef struct t_list{
     dll_e *first;
     dll_e *act;
     dll_e *last;
} dll_t;

/**
 * @brief initialize dll list
 * @param  l list to be initialized 
 */
void dll_init (dll_t *l);

/**
 * @brief insert element into the first position
 * @param  l list to which new element will be added  
 * @param  t new elem data
 * @return returns false if malloc fails   
 */
bool dll_insert_first (dll_t *l, token_t t);

/**
 * @brief insert element into the last position
 * @param  l list to which new element will be added  
 * @param  t new elem data
 * @return returns false if malloc fails  
 */
bool dll_insert_last (dll_t *l, token_t t);

/**
 * @brief insert element after current position
 * @param  l list to which new element will be added  
 * @param  t new elem data
 * @return returns false if malloc fails   
 */
bool dll_insert_after (dll_t *l, token_t t);

/**
 * @brief delete element from the first position
 * @param  l list to which element will be deleted  
 */
void dll_delete_first(dll_t *l);

/**
 * @brief delete element from the last position
 * @param  l list to which element will be deleted  
 */
void dll_delete_last(dll_t *l);

/**
 * @brief delete element after current position
 * @param  l list to which element will be deleted  
 */
void dll_delete_after(dll_t *l);

/**
 * @brief delete element before current position
 * @param  l list to which element will be deleted  
 */
void dll_delete_before(dll_t *l);

/**
 * @brief  first element of list becomes the current active
 * @param  l list to set active pointer to first position 
 */
void dll_first(dll_t *l);

/**
 * @brief  active element of list moves to next element in list
 * @param  l list to set active pointer to first position 
 */
void dll_next(dll_t *l);

/**
 * @brief  last element of list becomes the current active
 * @param  l list to set active pointer to last position 
 */
void dll_last(dll_t *l);

/**
 * @brief  active element of list moves to previous element in list
 * @param  l list to set active pointer to first position 
 */
void dll_prev(dll_t *l);

/**
 * @brief  answers if provided list is initialized 
 * @param  l dll list
 * @return returns true if list is active(initialized)
 */
bool dll_active(dll_t *l);

/**
 * @brief  provides data of the active element from list  
 * @param  l list with active element
 * @return returns data stored in active pointer 
 */
token_t dll_get_value(dll_t *l);

/**
 * @brief  provides data of the first element from list, error if list empty 
 * @param  l list with at least one element
 * @return returns data stored in first pointer 
 */
token_t dll_get_first(dll_t *l);

/**
 * @brief  sets data of current active element  
 * @param  l list with active element
 * @param  t data to be writen into element 
 */
void dll_set_value(dll_t *l, token_t t);

#endif