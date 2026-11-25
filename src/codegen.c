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
#include "stdlib.h"
#include "error.h"

static const char *const builtin_names[] = {
    "readLine",
    "readInt",
    "readDouble",
    "readBoolean",
    "print",
    "toStr",
    "toInt",
    "strLength",
    "subStr",
    "ord",
    "chr",
};

static ast_t *program_root = NULL;
/*
static const char **declared = NULL;
static size_t declared_cnt = 0;
static size_t declared_cap = 0;

static void declared_reset(void) {
    declared_cnt = 0;
}

static void declare_var(const char *name) {
    for(size_t i = 0; i < declared_cnt; i++) {
        if(strcmp(declared[i], name) == 0)
            return;
    }
    if(declared_cnt == declared_cap) {
        size_t cap = declared_cap ? declared_cap * 2 : 16;
        const char **tmp = realloc(declared, cap * sizeof *tmp);
        if(tmp == NULL) {
            fprintf(stderr, "ERR: memory allocation failed in declare_var\n");
            exit(ERR_INTERNAL);
        }
        declared = tmp;
        declared_cap = cap;
    }
    declared[declared_cnt++] = name;
    printf("DEFVAR LF@%s\n", name);
}
    */

static ast_t *class_def_find(const char *name) {
    if(name == NULL || program_root == NULL)
        return NULL;
    for(ast_t *d = program_root->as.program.defs; d; d = d->next) {
        if(d->kind == AST_CLASS_DEF && strcmp(d->name, name) == 0)
            return d;
    }
    return NULL;
}

static int class_field_slot(ast_t *cls, const char *field) {
    int slot = 1;
    for(ast_t *p = cls->as.class_def.params; p; p = p->next, slot++) {
        if(strcmp(p->name, field) == 0)
            return slot;
    }
    return -1;
}

static void emit_const(ast_t *lit) {
    switch(lit->type->type_kind) {
        case T_INT:
            printf("int@%d", lit->as.literal.value.i);
            break;
        case T_DOUBLE:
            printf("float@%a", lit->as.literal.value.d);
            break;
        case T_BOOL:
            printf("bool@%s", lit->as.literal.value.i ? "true" : "false");
            break;
        case T_STRING:
            printf("string@");
            for(const unsigned char *s = (const unsigned char *)lit->as.literal.value.s.data; *s; s++) {
                if(*s <= 32 || *s == 35 || *s == 92)
                    printf("\\%03d", *s);
                else
                    putchar(*s);
            }
            break;
        default:
            printf("nil@nil");
            break;
    }
}

static void emit_runtime_type(const char *rt, const char *fail) {
    printf("TYPE GF@$TMP2 GF@$TMP1\n");
    printf("JUMPIFNEQ %s GF@$TMP2 string@%s\n", fail, rt);
}

static void emit_type_test(type_t *t, const char *fail) {
    static unsigned union_count = 0;

    if(t == NULL)
        return;

    switch(t->type_kind) {
        case T_INT:    emit_runtime_type("int", fail);    break;
        case T_DOUBLE: emit_runtime_type("float", fail);  break;
        case T_STRING: emit_runtime_type("string", fail); break;
        case T_BOOL:   emit_runtime_type("bool", fail);   break;
        case T_UNIT:   emit_runtime_type("nil", fail);    break;
        case T_CLASS:
            // arrays are only used for case classes, the tag tells which one
            emit_runtime_type("array", fail);
            printf("ARRAYGET GF@$TMP2 GF@$TMP1 int@0\n");
            printf("JUMPIFNEQ %s GF@$TMP2 string@%s\n", fail, t->class_name);
            break;
        case T_UNION: {
            // matches if any member matches
            unsigned id = union_count++;
            unsigned k = 0;
            char next[48];
            for(union_elem *m = t->members; m; m = m->next, k++) {
                snprintf(next, sizeof next, "$UNION$%u$%u", id, k);
                emit_type_test(m->union_type, next);
                printf("JUMP $UNION$%u$OK\n", id);
                printf("LABEL %s\n", next);
            }
            printf("JUMP %s\n", fail);
            printf("LABEL $UNION$%u$OK\n", id);
            break;
        }
        default: // T_ANY: always matches
            break;
    }
}

static void emit_pattern(ast_t *pat, const char *fail) {
    switch(pat->kind) {
        case AST_CASE_SINK:
            break;

        case AST_CASE_LITERAL:
            // EQ/JUMPIFNEQ on different types is a runtime error, so check the type first
            if(pat->type->type_kind != T_UNIT)
                emit_type_test(pat->type, fail);
            printf("JUMPIFNEQ %s GF@$TMP1 ", fail);
            emit_const(pat);
            printf("\n");
            break;

        case AST_CASE_TYPED:
            emit_type_test(pat->type, fail);
            printf("MOVE LF@%s GF@$TMP1\n", pat->name);
            break;

        case AST_CASE_CLASS: {
            type_t cls_type = { T_CLASS, pat->name, NULL };
            emit_type_test(&cls_type, fail);
            int slot = 1;
            for(ast_t *f = pat->as.class.fields; f; f = f->next, slot++)
                printf("ARRAYGET LF@%s GF@$TMP1 int@%d\n", f->name, slot);
            break;
        }

        default:
            fprintf(stderr, "ERR: node kind %d is not a pattern\n", pat->kind);
            break;
    }
}

static void init_params(ast_t *node) {
    //declare_var(node->name);
    printf("DEFVAR LF@%s$%d\n", node->name, node->shadow);
    if(node->next)
        init_params(node->next);
    printf("POPS LF@%s$%d\n", node->name, node->shadow);
}

static void find_declarations(ast_t *node) {
    if(node == NULL)
        return;

    switch(node->kind) {
        case AST_VAL:
        case AST_VAR:
        case AST_CASE_TYPED:
            //declare_var(node->name);
            printf("DEFVAR LF@%s$%d\n", node->name, node->shadow);
            break;
        case AST_CASE_CLASS:
            for(ast_t *f = node->as.class.fields; f; f = f->next)
                //declare_var(f->name);
                printf("DEFVAR LF@%s$%d\n", node->name, node->shadow);
            break;
        case AST_FOR:
            printf("DEFVAR LF@%s$%d\n",  node->name, node->shadow);
            printf("DEFVAR LF@$to$%d\n", node->shadow);
            printf("DEFVAR LF@$by$%d\n", node->shadow);
        default:
            break;
    }

    for(int i = 0; i < AST_MAX_CHILDREN; i++) {
        for(ast_t *c = ast_child(node, i); c; c = c->next)
            find_declarations(c);
    }
}



// main function of codegen
void generate_node(ast_t *node) {
    ast_t *list_item;
    static used_builtin_t used_builtins = {0};

    static unsigned if_count = 0;
    static unsigned while_count = 0;
    static unsigned match_count = 0;
    static unsigned and_or_count = 0;


    if(node == NULL) {
        fprintf(stderr, "ERR: generating NULL node\n");
        return;
    }

    fprintf(stderr, "DEBUG: Generating node %d\n", node->kind);

    switch(node->kind) {
        case AST_PROGRAM:
            program_root = node;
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

            generate_builtin_func(used_builtins);
            break;

        case AST_FUNC_DEF:
            if(node->as.func.is_main)
                printf("LABEL $MAIN\n");
            else
                printf("LABEL %s\n", node->name);
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");
            //declared_reset();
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
            printf("POPFRAME\n");
            printf("RETURN\n");
            break;

        case AST_CALL: {
            ast_t *cls = class_def_find(node->name);
            if(cls) {
                int fields = ast_list_len(cls->as.class_def.params);
                for(list_item = node->as.call.args; list_item; list_item = list_item->next)
                    generate_node(list_item);
                printf("NEWARRAY GF@$TMP3 int@%d\n", fields + 1);
                printf("ARRAYSET GF@$TMP3 int@0 string@%s\n", cls->name); // tag
                for(int slot = fields; slot >= 1; slot--) { // last argument is on top
                    printf("POPS GF@$TMP1\n");
                    printf("ARRAYSET GF@$TMP3 int@%d GF@$TMP1\n", slot);
                }
                printf("PUSHS GF@$TMP3\n");
                break;
            }
            
            //check if func is builtin
            for(short idx = 0; idx < BUILTIN_COUNT; idx++) {
                if(strcmp(node->name, builtin_names[idx]) == 0)
                    used_builtins[idx] = true;
            }
            
            for(list_item = node->as.call.args; list_item; list_item = list_item->next)
                generate_node(list_item);
            printf("CALL %s\n", node->name);
            break;
        }

        case AST_IF:
            unsigned if_loc = if_count++;
            if(node->as.if_node.else_node == NULL) {
                generate_node(node->as.if_node.cond);
                printf("PUSHS bool@false\n");
                printf("JUMPIFEQS ENDIF$%d\n", if_loc);
                generate_node(node->as.if_node.then_node);
                printf("LABEL ENDIF$%d\n", if_loc);
            }
            else {
                generate_node(node->as.if_node.cond);
                printf("PUSHS bool@false\n");
                printf("JUMPIFEQS ELSE$%d\n", if_loc);
                generate_node(node->as.if_node.then_node);
                printf("JUMP ENDIF$%d\n", if_loc);
                printf("LABEL ELSE$%d\n", if_loc);
                generate_node(node->as.if_node.else_node);
                printf("LABEL ENDIF$%d\n", if_loc);
            }
            break;

        case AST_WHILE:
            unsigned while_loc = while_count++;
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
            /*
            int s = node->shadow;
            // i
            generate_node(node->as.for_loop.from);
            printf("POPS LF@%s$%d\n",  node->name, node->shadow);
            // to
            generate_node(node->as.for_loop.to);
            printf("POPS LF@$to$%d\n", s);
            // by
            if(node->as.for_loop.step) {
                generate_node(node->as.for_loop.step);
                printf("POPS LF@$by$%d\n", s);
            }
            else
                printf("MOVE LF@$by$%d int@1\n", s);
            // check if i == to
            printf("JUMPIFEQ ENDFOR$%d LF@i$%d LF@$to$%d\n", s, s, s);
            // body
            printf("LABEL FOR$%d\n", s);
            generate_node(node->as.for_loop.body);
            // increment i by step
            printf("ADD LF@i$%d LF@i$%d LF@$by$%d\n", s, s, s);
            // check if i == to
            printf("JUMPIFNEQ FOR$%d LF@i$%d LF@$to$%d\n", s, s, s);
            printf("LABEL ENDFOR$%d\n", s);
            break;
            */
            const char *v = node->name;
            int s = node->shadow;
            ast_t *step = node->as.for_loop.step;
            bool incl = node->as.for_loop.inclusive;
            const char *exit_val = incl ? "true" : "false";

            // from, to, step: evaluated exactly once, left to right
            generate_node(node->as.for_loop.from);
            printf("POPS LF@%s$%d\n", v, s);
            generate_node(node->as.for_loop.to);
            printf("POPS LF@$to$%d\n", s);
            if(step) {
                generate_node(step);
                printf("POPS LF@$by$%d\n", s);
                // step == 0 -> runtime error 40
                printf("JUMPIFNEQ $FOR$STEPOK$%d LF@$by$%d int@0\n", s, s);
                printf("EXIT int@40\n");
                printf("LABEL $FOR$STEPOK$%d\n", s);
            }
            else
                printf("MOVE LF@$by$%d int@1\n", s);

            printf("LABEL $FOR$%d\n", s);

            // loop condition
            if(step) {
                printf("GT GF@$TMP1 LF@$by$%d int@0\n", s);
                printf("JUMPIFEQ $FOR$NEG$%d GF@$TMP1 bool@false\n", s);
            }
            // positive step: to -> exit when i > to, until -> exit when !(i < to)
            printf("%s GF@$TMP1 LF@%s$%d LF@$to$%d\n", incl ? "GT" : "LT", v, s, s);
            printf("JUMPIFEQ $ENDFOR$%d GF@$TMP1 bool@%s\n", s, exit_val);
            if(step) {
                printf("JUMP $FOR$BODY$%d\n", s);
                // negative step: to -> exit when i < to, until -> exit when !(i > to)
                printf("LABEL $FOR$NEG$%d\n", s);
                printf("%s GF@$TMP1 LF@%s$%d LF@$to$%d\n", incl ? "LT" : "GT", v, s, s);
                printf("JUMPIFEQ $ENDFOR$%d GF@$TMP1 bool@%s\n", s, exit_val);
                printf("LABEL $FOR$BODY$%d\n", s);
            }

            // guards: any false guard skips the body, but still increments
            for(ast_t *g = node->as.for_loop.guards; g; g = g->next) {
                generate_node(g);
                printf("PUSHS bool@false\n");
                printf("JUMPIFEQS $FOR$NEXT$%d\n", s);
            }

            generate_node(node->as.for_loop.body);

            printf("LABEL $FOR$NEXT$%d\n", s);
            printf("ADD LF@%s$%d LF@%s$%d LF@$by$%d\n", v, s, v, s, s);
            printf("JUMP $FOR$%d\n", s);
            printf("LABEL $ENDFOR$%d\n", s);
            break;

        case AST_VAL: // declarations handled at the beginning of function
        case AST_VAR:
        case AST_ASSIGN:
            generate_node(node->as.ass.value);
            printf("POPS LF@%s$%d\n", node->name, node->shadow);
            break;
            
        case AST_ID:
            printf("PUSHS LF@%s$%d\n", node->name, node->shadow);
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
                    if(node->as.unop.operand->type->type_kind == T_DOUBLE)
                        printf("INT2FLOATS\n");
                    printf("MULS\n");
                    break;
                default:
                    fprintf(stderr, "WARNING: UnOp %d not yet supported\n", node->as.unop.op);
                    break;
            }
            break;

        case AST_BINOP:
            // and, or need to short-circuit -- cannot generate both operands
            if(node->as.binop.op == TOK_AND) {
                unsigned id = and_or_count++;
                generate_node(node->as.binop.left);
                printf("PUSHS bool@false\n");
                printf("JUMPIFEQS $AND$FALSE$%u\n", id);   // left == false -> přeskoč right
                generate_node(node->as.binop.right);
                printf("JUMP $AND$END$%u\n", id);
                printf("LABEL $AND$FALSE$%u\n", id);
                printf("PUSHS bool@false\n");
                printf("LABEL $AND$END$%u\n", id);
                break;
            }
            if(node->as.binop.op == TOK_OR_2) {
                unsigned id = and_or_count++;
                generate_node(node->as.binop.left);
                printf("PUSHS bool@true\n");
                printf("JUMPIFEQS $OR$TRUE$%u\n", id);     // left == true -> přeskoč right
                generate_node(node->as.binop.right);
                printf("JUMP $OR$END$%u\n", id);
                printf("LABEL $OR$TRUE$%u\n", id);
                printf("PUSHS bool@true\n");
                printf("LABEL $OR$END$%u\n", id);
                break;
            }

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
                {
                    printf("POPS GF@$TMP2\n");
                    printf("POPS GF@$TMP1\n");
                    printf("CONCAT GF@$TMP3 GF@$TMP1 GF@$TMP2\n");
                    printf("PUSHS GF@$TMP3\n");
                }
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
                printf("NOTS\n");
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

        case AST_MATCH: {
        unsigned match_loc = match_count++;
        unsigned case_no = 0;
        char fail[48];
        generate_node(node->as.match.value);

            for(list_item = node->as.match.cases; list_item; list_item = list_item->next) {
                ast_t *pat = list_item->as.case_node.pattern;
                ast_t *guard = list_item->as.case_node.guard;
                snprintf(fail, sizeof fail, "$CASE$%u$%u", match_loc, case_no + 1);

                printf("LABEL $CASE$%u$%u\n", match_loc, case_no);
                printf("POPS GF@$TMP1\n");
                printf("PUSHS GF@$TMP1\n");
                emit_pattern(pat, fail);

                if(guard) {
                    generate_node(guard);
                    printf("PUSHS bool@false\n");
                    printf("JUMPIFEQS %s\n", fail);
                }

                printf("POPS GF@$TMP3\n"); // drop the matched value
                generate_node(list_item->as.case_node.body);
                printf("JUMP $ENDMATCH$%u\n", match_loc);
                case_no++;
            }

            printf("LABEL $CASE$%u$%u\n", match_loc, case_no);
            printf("LABEL $ENDMATCH$%u\n", match_loc);
            break;
        }

        case AST_MEMBER: {
        // p.x : read attribute x from the class array
        ast_t *obj = node->as.member.object;
        ast_t *cls = (obj->type != NULL) ? class_def_find(obj->type->class_name) : NULL;
        int slot = cls ? class_field_slot(cls, node->name) : -1;
        if(slot < 0) {
            fprintf(stderr, "ERR: unknown attribute %s\n", node->name);
            break;
        }
        generate_node(obj);
        printf("POPS GF@$TMP1\n");
        printf("ARRAYGET GF@$TMP2 GF@$TMP1 int@%d\n", slot);
        printf("PUSHS GF@$TMP2\n");
        break;
    }
        
        case AST_CASE:
        case AST_CASE_LITERAL:
        case AST_CASE_TYPED:
        case AST_CASE_CLASS:
        case AST_CASE_SINK:
            fprintf(stderr, "ERR: case/pattern node %d should be handled by AST_MATCH\n", node->kind);
            break;
        
        default:
            fprintf(stderr, "WARNING: AST node kind %d not yet supported\n", node->kind);
            break;
    }
    return;
}