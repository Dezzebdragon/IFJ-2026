/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/
#include "ifj26.h"
#include <stdio.h>
#include <stdlib.h>

void exit_error(int error, char *msg){
    const char *type;
    switch (error){
        case ERR_LEX:      type = "lexical error"; break;
        case ERR_SYNTAX:   type = "syntax error"; break;
        case ERR_UNDEF:    type = "semantic error (undefined)"; break;
        case ERR_REDEF:    type = "semantic error (redefinition)"; break;
        case ERR_ARGS:     type = "semantic error (arguments)"; break;
        case ERR_TYPE:     type = "semantic error (type compatibility)"; break;
        case ERR_CONST:    type = "semantic error (immutable assignment)"; break;
        case ERR_SEM:      type = "semantic error"; break;
        case ERR_INTERNAL: type = "internal error"; break;
        default:           type = "unknown error"; error = ERR_INTERNAL; break;
    }

    if (msg != NULL){
        fprintf(stderr, "Error %d - %s: %s\n", error, type, msg);
    }else{
        fprintf(stderr, "Error %d - %s\n", error, type);
    }
    exit(error);
}


int main(){



    return 0;
}