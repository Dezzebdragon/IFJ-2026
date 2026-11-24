/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Adam Krčmář (xkrcmaa00)
*/

#include "codegen.h"
#include "ast.h"

#include "stdio.h"
#include "stdbool.h"
#include "string.h"

void init_params(ast_t *node) {
    printf("DEFVAR LF@%s\n", node->name);
    if(node->next)
        init_params(node->next);
    printf("POPS %s\n", node->name);
}

bool builtin_fun(ast_t *node)
{
    static unsigned bool2str_count = 0;
    fprintf(stderr, "DEBUG: builtin %s\n", node->name);

    if (node->name == NULL) {
        return false;
    }

    if (strcmp(node->name, "print") == 0) {
        generate_node(node->as.call.args);
        printf("POPS GF@$TMP1\n");
        printf("WRITE GF@$TMP1\n");

    } else if (strcmp(node->name, "readLine") == 0) {
        printf("READ GF@$TMP1 string\n");
        printf("PUSHS GF@$TMP1\n");

    } else if (strcmp(node->name, "readInt") == 0) {
        printf("READ GF@$TMP1 int\n");
        printf("PUSHS GF@$TMP1\n");

    } else if (strcmp(node->name, "readDouble") == 0) {
        printf("READ GF@$TMP1 float\n");
        printf("PUSHS GF@$TMP1\n");

    } else if (strcmp(node->name, "readBoolean") == 0) {
        printf("READ GF@$TMP1 bool\n");
        printf("PUSHS GF@$TMP1\n");

    } else if (strcmp(node->name, "toStr") == 0) {
        switch(node->as.func.params->type->type_kind) {
            case T_INT: printf("INT2STRS"); break;
            case T_DOUBLE: printf("DOUBLE2STRS"); break;
            case T_STRING: break;
            case T_UNIT: printf("POPS $TMP1\nPUSHS string@nil\n"); break;
            case T_BOOL:
                printf("PUSHS bool@true\n");
                printf("JMPIFNEQS $FALSE$%d\n", bool2str_count);
                printf("PUSHS string@true\n");
                printf("JMP $ENDBOOL$%d\n", bool2str_count);
                printf("LABEL $FALSE$%d\n", bool2str_count);
                printf("PUSHS string@false\n");
                printf("LABEL $ENDBOOL$%d\n", bool2str_count);
                bool2str_count++;
                break;
            default: break;
        }

    } else if (strcmp(node->name, "toInt") == 0) {
        printf("FLOAT2INTS\n");

    } else if (strcmp(node->name, "strLength") == 0) {
        printf("POPS GF@$TMP1\n");
        printf("STRLEN GF@$TMP2 GF@$TMP1\n");
        printf("PUSHS GF@$TMP2\n");

    } else if (strcmp(node->name, "subStr") == 0) {
        fprintf(stderr, "WARNING: TODO subStr\n");
        
    } else if (strcmp(node->name, "ord") == 0) {
        fprintf(stderr, "WARNING: TODO ord\n");
        
    } else if (strcmp(node->name, "chr") == 0) {
        fprintf(stderr, "WARNING: TODO chr\n");
        
    } else {
        return false;
    }

    return true;
}

void find_declarations(ast_t *node) {

    fprintf(stderr, "DEBUG: Finding declarations in %d node \n", node->kind);

    ast_t *list_item;
    switch(node->kind) {
        case AST_BLOCK:
            list_item = node->as.block.stmts;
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
        default:
        // var declaration cannot be here
        return;
    }
}

void generate_node(ast_t *node) {
    ast_t *list_item;
    static unsigned if_count = 0;
    static unsigned while_count = 0;


    if(node == NULL) {
        fprintf(stderr, "ERR: generating NULL node\n");
        return;
    }

    fprintf(stderr, "DEBUG: Generating node %d\n", node->kind);

    switch(node->kind) {
        case AST_PROGRAM:
            printf(".IFJcode26\n\n");
            printf("DEFVAR GF@$TMP1\n");
            printf("DEFVAR GF@$TMP2\n");
            printf("DEFVAR GF@$TMP3\n");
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
            // TODO name mangling

            generate_node(node->as.func.body);
  
            printf("POPFRAME\n");
            if(node->as.func.is_main)
                printf("EXIT int@0\n\n");
            else
                printf("RETURN\n\n");
            break;

        case AST_PARAM:
            fprintf(stderr, "ERR: AST_PARAM should be handled elsewhere\n");
            break;

        case AST_BLOCK:
            list_item = node->as.block.stmts;
            while(list_item) {
                generate_node(list_item);
                list_item = list_item->next;
            }
            break;

        case AST_RETURN:
            generate_node(node->as.ass.value);
            break;

        case AST_CALL:
            // check if called function is one of bultin
            if(builtin_fun(node))
                break;
                
            list_item = node->as.call.args;
            while(list_item) {
                printf("PUSHS LF@%s\n", list_item->name);
                list_item = list_item->next;
            }
            printf("CALL %s\n", node->name);
            break;

        case AST_IF:
            unsigned if_loc = if_count;
            if_count++;
            if(node->as.if_node.else_node == NULL) {
                generate_node(node->as.if_node.cond);
                printf("PUSHS bool@false\n"); // muze vyhodnocovat i int jak v c?
                printf("JUMPIFEQS ENDIF$%d\n", if_loc);
                generate_node(node->as.if_node.then_node);
                printf("LABEL ENDIF$%d\n", if_loc);
            }
            else {
                generate_node(node->as.if_node.cond);
                printf("PUSHS bool@false\n");
                printf("JUMPIFEQS ELSE$%d\n", if_loc);
                generate_node(node->as.if_node.then_node);
                printf("JMUP ENDIF$%d\n", if_loc);
                printf("LABEL ELSE$%d\n", if_loc);
                generate_node(node->as.if_node.else_node);
                printf("LABEL ENDIF$%d\n", if_loc);
            }
            break;

        case AST_WHILE:
            unsigned while_loc = while_count;
            while_count++;
            generate_node(node->as.loop.cond);
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS ENDWHILE$%d\n", while_loc);
            printf("LABEL WHILE$%d\n", while_loc);
            generate_node(node->as.loop.body);
            generate_node(node->as.loop.cond);
            printf("PUSHS bool@true\n");
            printf("JUMPIFEQS WHILE$%d\n", while_loc);
            printf("LABEL ENDWHILE$%d\n", while_loc);
            break;

        case AST_FOR:
        // TODO pupin
        break;

        case AST_VAL: // declarations handled at the beginning of function
        case AST_VAR:
        case AST_ASSIGN:
            generate_node(node->as.ass.value);
            printf("POPS LF@%s\n", node->name);
            break;
            
        case AST_ID:
            printf("PUSHS LF@%s\n", node->name);
            break;
        
        case AST_LITERAL:
            if(!node->type) {fprintf(stderr, "ERR: type NULL in literal\n"); return;}
            switch(node->type->type_kind) {
                case T_INT:
                    printf("PUSHS int@%d\n", node->as.literal.value.i);
                    break;
                case T_DOUBLE:
                    printf("PUSHS float@%a\n", node->as.literal.value.d);
                    break;
                case T_BOOL:
                    if(node->as.literal.value.i)
                        printf("PUSHS bool@true\n");
                    else
                        printf("PUSHS bool@false\n");
                    break;
                case T_STRING:
                    printf("PUSHS string@");
                    // IFJ26 string lit format -> IFJ26Code string lit format
                    const char *s = node->as.literal.value.s.data;
                    fprintf(stderr, "DEBUG: string lit: %s\n", s);
                    while (*s) {
                        if (*s <= 32 || *s == 35 || *s == 92)
                            printf("\\%03d", *s);
                        else
                            putchar(*s);
                        s++;
                    }
                    printf("\n");
                    break;
                case T_UNIT:
                    printf("PUSHS nil@nil\n");
                    break;
                default:
                    fprintf(stderr, "WARNING: Literal %d not yet supported\n", node->type->type_kind);
                    break;
            }
            break;

        case AST_UNOP:
            generate_node(node->as.unop.operand);
            switch(node->as.unop.op) {
                case TOK_NOT:
                    printf("NOTS\n");
                    break;
                case TOK_MINUS:
                    printf("PUSHS int@-1\n");
                    printf("MULS\n");
                    break;
                default:
                    fprintf(stderr, "WARNING: UnOp %d not yet supported\n", node->as.unop.op);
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
                break;
            case TOK_AND:
                printf("ANDS\n");
                break;
            case TOK_OR_2:
                printf("ORS\n");
                break;
            default:
                fprintf(stderr, "WARNING: BinOp %d not yet supported", node->as.binop.op);
                break;
            }
            break;

        case AST_INT_TO_DOUBLE:
        fprintf(stderr, "BAF\n");
        generate_node(node->as.conv.operand);
        printf("INT2FLOATS\n");
        break;

//-----------------------WYKY--------------------------
        case AST_TYPE_DEF:
        break;

        case AST_CLASS_DEF:
        break;

        case AST_MATCH:
        break;

        case AST_CASE:
        break;

        case AST_MEMBER:
        break;
        
        // patterns inside case
        case AST_CASE_LITERAL:
        break;

        case AST_CASE_TYPED:
        break;

        case AST_CASE_CLASS:
        break;

        case AST_CASE_SINK:
        break;
        
        default:
            fprintf(stderr, "WARNING: AST node kind %d not yet supported\n", node->kind);
            break;
    }
    return;
}