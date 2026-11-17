/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00)
*/

#include "codegen.h"
#include "ast.h"

void generate_node(ast_t *node) {
    ast_t *list_item;

    switch (node->kind) {
        case AST_PROGRAM:
            printf(".IFJcode26\n\n");
            printf("JUMP $main\n\n"); // TODO prejmenovat main

            list_item = node->as.program.defs;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            break;

        case AST_FUNC_DEF:
            printf("LABEL %s\n", node->name);
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");

            list_item = node->as.func.params;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            // TODO vyhledat vsechny deklarace promennych -- asi?
            // TODO naplnit parametry -- oboustranne zretezit

            generate_node(node->as.func.body); //???
            /*
            list_item = node->as.func.body;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            */

            printf("POPFRAME\n");
            if(node->as.func.is_main)
                printf("EXIT int@0\n\n");
            else
                printf("RETURN\n\n");
            break;

        case AST_BLOCK:
            list_item = node->as.block.stmts;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            break;
            
    }
}