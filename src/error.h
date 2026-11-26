/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/

#ifndef ERROR_H
#define ERROR_H

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * add exit_error header to error.h and koment it with doxygen comment 
 */


typedef enum {
    ERR_OK       = 0,  // translation finished without error
    ERR_LEX      = 1,  // lexical error
    ERR_SYNTAX   = 2,  // syntax error
    ERR_UNDEF    = 3,  // undefined function/variable/type, missing @main
    ERR_REDEF    = 4,  // redefinition of function/variable/type
    ERR_ARGS     = 5,  // wrong number/type of arguments, invalid @main params
    ERR_TYPE     = 6,  // type compatibility / type inference error
    ERR_CONST    = 7,  // assignment to immutable variable or parameter
    ERR_SEM      = 10, // other semantic errors
    ERR_INTERNAL = 99  // internal compiler error
} err_code_t;

/**
 * @brief writes error message on stderr and exits program with given exit code
 * @param err exit code (see err_code_t)
 * @param msg error message
 */
void exit_error(err_code_t err, char *msg);

#endif