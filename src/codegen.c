/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00)
*/

#include "codegen.h"
#include "ast.h"

#include "stdio.h"
#include "stdbool.h"

void init_params(ast_t *node) {
    printf("DEFVAR LF@%s\n", node->name);
    if(node->next)
        init_params(node->next);
    printf("POPS %s\n", node->name);
}

void find_declarations(ast_t *node) {
    ast_t *list_item;
    switch(node->kind) {
        case AST_BLOCK:
            while(list_item) {
                find_declarations(list_item);
                list_item = list_item->next;
            }
            break;
        case AST_WHILE:
            find_declarations(node->as.loop.body);
            break;
        case AST_FOR:
            // TODO kde jeste ve scale ve for loop jde deklarovat promenna?
            find_declarations(node->as.for_loop.body);
            break;
        case AST_IF:
            find_declarations(node->as.if_node.then_node);
            find_declarations(node->as.if_node.else_node);
            break;
        case AST_VAL:
        case AST_VAR:
            printf("DEFVAR LF@%s\n", node->name);
            break;
    }
}

void generate_node(ast_t *node) {
    ast_t *list_item;
    static unsigned if_count = 0;
    unsigned if_loc;
    static unsigned while_count = 0;
    unsigned while_loc;

    switch(node->kind) {
        case AST_PROGRAM:
            printf(".IFJcode26\n\n");
            printf("DEFVAR GF@$TMP1\n");
            printf("DEFVAR GF@$TMP2\n");
            printf("JUMP $MAIN\n\n");

            list_item = node->as.program.defs;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            break;

        case AST_FUNC_DEF:
            if(node->as.func.is_main)
                printf("LABEL $MAIN\n");
            else
                printf("LABEL %s\n", node->name);
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");
            if(node->as.func.params)
                init_params(node->as.func.params);
            // moove all var/val declarations from this function here
            find_declarations(node->as.func.body);

            generate_node(node->as.func.body);
  
            printf("POPFRAME\n");
            if(node->as.func.is_main)
                printf("EXIT int@0\n\n");
            else
                printf("RETURN\n\n");
            break;

        case AST_PARAM:
            fprintf(stderr, "WARNING: AST_PARAM should be handled elsewhere\n");
            break;

        case AST_BLOCK:
            list_item = node->as.block.stmts;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            break;

        case AST_RETURN:
            generate_node(node->as.ass);
            break;

        case AST_CALL:
            list_item = node->as.call.args;
            while(list_item) {
                printf("PUSHS LF@%s\n", list_item->name);
            }
            break;

        case AST_IF:
            if_loc = if_count;
            if_count++;
            generate_node(node->as.if_node.cond);
            printf("PUSHS %a\n", false);
            printf("JUMPIFEQS ELSE$%d\n", if_loc);
            if(node->as.if_node.then_node)
                generate_node(node->as.if_node.then_node);
            printf("JMUP ENDIF$%d\n", if_loc);
            printf("LABEL ELSE$%d\n", if_loc);
            if(node->as.if_node.else_node)
                generate_node(node->as.if_node.else_node);
            printf("LABEL ENDIF$%d\n", if_loc);
            
        case AST_VAL: // declarations handled at the beginning of function
        case AST_VAR:
        case AST_ASSIGN:
            generate_node(node->as.ass);
            printf("POPS LF@%s\n", node->name);
            break;
            
        case AST_ID:
            printf("PUSHS %s\n", node->name);
            break;
        
        case AST_LITERAL:
            switch(node->type->type_kind) {
                case T_INT:
                    printf("PUSHS %a\n", node->as.literal.value.i);
                    break;
                case T_DOUBLE:
                    printf("PUSHS %a\n", node->as.literal.value.d);
                default:
                    fprintf(stderr, "WARNING: Literal not yet supported");
                    break;
            }
            break;

        case AST_UNOP:
            generate_node(node->as.unop.operand);
            switch(node->as.unop.op) {
                case TOK_NOT:
                    printf("NOTS\n");
                    break;
                default:
                    fprintf(stderr, "WARNING: UnOp not yet supported");
                    break;
            }
            break;

        case AST_BINOP:
            generate_node(node->as.binop.left);
            generate_node(node->as.binop.right);
            switch (node->as.binop.op)
            {
            case TOK_STAR:
                printf("MULS\n");
                break;
            case TOK_DIV:
                if(node->as.binop.left->type->type_kind == T_DOUBLE)
                    printf("DIVS\n");
                else 
                    printf("IDIVS\n");
                break;
            case TOK_PLUS:
                if(node->as.binop.left->type->type_kind == T_STRING)
                    fprintf(stderr, "WARNING: TODO concat\n");
                else
                    printf("ADDS\n");
                break;
            case TOK_MINUS:
                printf("SUBS\n");
                break;
            case TOK_LESS:
                printf("LTS\n");
                break;
            case TOK_GREATER:
                printf("GTS\n");
                break;
            case TOK_LESS_EQ:
                printf("POPS GF@$TMP1\n");
                printf("POPS GF@$TMP2\n");
                printf("PUSHS GF@$TMP2\n");
                printf("PUSHS GF@$TMP1\n");
                printf("LTS\n");
                printf("PUSHS GF@$TMP2\n");
                printf("PUSHS GF@$TMP1\n");
                printf("EQS\n");
                printf("ORS\n");
                break;
            case TOK_GREATER_EQ:
                printf("POPS GF@$TMP1\n");
                printf("POPS GF@$TMP2\n");
                printf("PUSHS GF@$TMP2\n");
                printf("PUSHS GF@$TMP1\n");
                printf("GTS\n");
                printf("PUSHS GF@$TMP2\n");
                printf("PUSHS GF@$TMP1\n");
                printf("EQS\n");
                printf("ORS\n");
                break;
            case TOK_EQUALS:
                printf("EQS\n");
                break;
            case TOK_NOT_EQ:
                printf("EQS\n");
                printf("NOT\n");
            case TOK_AND:
                printf("ANDS\n");
                break;
            case TOK_OR_2:
                printf("ORS\n");
                break;
            default:
                fprintf(stderr, "WARNING: BinOp not yet supported");
                break;
            }
            
        default:
            fprintf(stderr, "WARNING: AST node kind %d not yet supported\n", node->kind);
            break;
    }
    return;
}