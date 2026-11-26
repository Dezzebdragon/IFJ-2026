/*
Project: Implementace překladače imperativního jazyka IFJ26.
Varianta: vv-BVS
Author: Daniel Christopher Vuckan (xvuckad00)
*/

#include "semantic.h"
#include <stdlib.h> 
#include <string.h>
#include "error.h"

//GLOBAL VARIABLE HELPERS

static ast_t *prog;
static tstack *sym;
static ast_t *current_function;
static int current_block;
static type_t sem_unit = { T_UNIT, NULL, NULL };
static int shadow_cnt;

//TYPES

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * generate semantic.h doxygen comments for functions 
 */

/**
 * @brief Replaces alias names in type by their real types (unions are flattened).
 * @param t Type to resolve, freed and replaced if it contains an alias.
 * @return Resolved type.
 */
static type_t *sem_alias_append(type_t *t);

/**
 * @brief Checks if two types are equal (unions regardless of member order).
 * @return true if equal.
 */
static bool type_equal(type_t *a, type_t *b);

/**
 * @brief Checks if union contains type (every member if t is union).
 * @param u Union type.
 * @param t Searched type.
 * @return true if contained.
 */
static bool union_has(type_t *u, type_t *t);

/**
 * @brief Checks if value of type src can be used where target is expected.
 * @return true if compatible (incl. Int to Double).
 */
static bool type_compatible(type_t *target, type_t *src);

/**
 * @brief Checks if type is kind k or union containing kind k.
 * @return true if found.
 */
static bool sem_has_kind(type_t *t, type_kind_t k);


//helpers

static void sem_shadow_new(ast_t *n, tdata *d){

    if (n->shadow == 0)
    {
        n->shadow = ++shadow_cnt;
    }
    d->shadow = n->shadow;
}

static void sem_shadow_use(ast_t *n, tdata *d){

    n->shadow = d->shadow;
}

/**
 * @brief Finds name in blocks of current function, then in global block.
 * @return Symtable data or NULL if not found.
 */
static tdata *sem_lookup(char *name);

/**
 * @brief Sets new type of given kind to node (old one freed).
 * @return New type of node.
 */
static type_t *sem_set_type(ast_t *n, type_kind_t kind);

/**
 * @brief Sets copy of type t to node (old one freed).
 * @return New type of node.
 */
static type_t *sem_copy_type(ast_t *n, type_t *t);

/**
 * @brief Wraps node into AST_INT_TO_DOUBLE (takes its place in list).
 * @return Conversion node.
 */
static ast_t *sem_convert(ast_t *node);

/**
 * @brief Checks value against target type, converts Int to Double if needed.
 * @param target Expected type.
 * @param value Analysed value node.
 * @param err Error code on mismatch.
 * @param msg Error message on mismatch.
 * @return Node to put back into parent (value or conversion).
 */
static ast_t *sem_fit(type_t *target, ast_t *value, err_code_t err, char *msg);

/**
 * @brief Checks if both binop operands are numeric, converts Int side to Double.
 * @return true if both operands are Int or Double.
 */
static bool sem_numeric_pair(ast_t *n);

/**
 * @brief Checks if node always ends with return (return, block, if with both branches).
 * @return true if it ends with return.
 */
static bool sem_ends_with_return(ast_t *n);

/**
 * @brief Checks case pattern against matched type, binds its names into current block.
 * @param pat Pattern node.
 * @param vt Type of matched value.
 * @return true for pattern that always matches (_).
 */
static bool sem_pattern(ast_t *pat, type_t *vt);


//nodes, each analyses its node and returns its result type

/** @brief Dispatches node by kind, skips already analysed nodes. */
static type_t *sem_analyze(ast_t *n);

/** @brief Variable or parameter use. */
static type_t *sem_id(ast_t *n);

/** @brief Block in its own scope, result is type of last statement. */
static type_t *sem_block(ast_t *n);

/** @brief Function definition, result is its (explicit or inferred) return type. */
static type_t *sem_func(ast_t *f);

/** @brief val / var definition, result is Unit. */
static type_t *sem_val(ast_t *n);

/** @brief Binary operation. */
static type_t *sem_binop(ast_t *n);

/** @brief Unary - or !. */
static type_t *sem_unop(ast_t *n);

/** @brief return [value], result is return type of function. */
static type_t *sem_return(ast_t *n);

/** @brief Call of function, builtin or class constructor. */
static type_t *sem_call(ast_t *n);

/** @brief Assignment to var, result is Unit. */
static type_t *sem_assign(ast_t *n);

/** @brief while loop, result is Unit. */
static type_t *sem_while(ast_t *n);

/** @brief for loop, result is Unit. */
static type_t *sem_for(ast_t *n);

/** @brief if statement or expression, result is common type of branches. */
static type_t *sem_if(ast_t *n);

/** @brief Case class attribute access, result is attribute type. */
static type_t *sem_member(ast_t *n);

/** @brief match expression, result is common type of case bodies. */
static type_t *sem_match(ast_t *n);

/** @brief Type alias or case class definition, result is Unit. */
static type_t *sem_type_def(ast_t *n);

static tdata *sem_lookup(char *name){

    tdata *d = sym_search_until(sym, name, current_block);

    if (d == NULL)
    {
        d = sym_search_global(sym, name);
    }
    return d;
}

static type_t *sem_set_type(ast_t *n, type_kind_t kind){

    type_free(n->type);
    n->type = type_create(kind);

    if (n->type == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return n->type;
}

static type_t *sem_copy_type(ast_t *n, type_t *t){
    
    type_free(n->type);
    n->type = type_copy(t);

    if (n->type == NULL)
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
    }
    return n->type;
}

static ast_t *sem_convert(ast_t *node){
    ast_t *conv = ast_new(AST_INT_TO_DOUBLE);

    //old node is child of conv
    conv->as.conv.operand = node;

    //if node was in list conv takes its place
    conv->next = node->next;
    node->next = NULL;

    //result is Double, created already checked
    sem_set_type(conv, T_DOUBLE);
    conv->state = SEM_DONE;
    return conv;
}

static bool sem_numeric_pair(ast_t *n){
    type_t *left = n->as.binop.left->type;
    type_t *right = n->as.binop.right->type;

    if (left == NULL || right == NULL || !(left->type_kind == T_INT || left->type_kind == T_DOUBLE) || !(right->type_kind == T_INT || right->type_kind == T_DOUBLE))
    {
        return false;
    }

    //Int op Double, left converted
    if (left->type_kind == T_INT && right->type_kind == T_DOUBLE)
    {
        n->as.binop.left = sem_convert(n->as.binop.left);
    }

    //Double op Int, right converted
    else if (left->type_kind == T_DOUBLE && right->type_kind == T_INT)
    {
        n->as.binop.right = sem_convert(n->as.binop.right);
    }

    return true;
}

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * we need a function that checks if an expr can be used where a value of a given type is expected ina sem_func todo comment
 */
static ast_t *sem_fit(type_t *target, ast_t *value, err_code_t err, char *msg){
    if (!type_compatible(target, value->type))
    {
        exit_error(err, msg);
    }

    //Int where Double expected (Double or union with Double but without Int)
    if (value->type->type_kind == T_INT && !sem_has_kind(target, T_INT) && !sem_has_kind(target, T_ANY) && sem_has_kind(target, T_DOUBLE))
    {
        return sem_convert(value);
    }
    return value;
}

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * create type_compatible function that compares two types ad returns true if they are the same or have compatible types
 * T_ANY compatible with any type 
 * T_INT with T_DOUBLE 
 * 
 * in union all members of source type have to fit 
 * in case some members of source type have to fit 
 */
static bool type_compatible(type_t *target, type_t *src){

    if (target == NULL || src == NULL)
    {
        return false;
    }

    if (target->type_kind == T_ANY)
    {
        return true;
    }

    if (type_equal(target, src))
    {
        return true;
    }

    //conv
    if (target->type_kind == T_DOUBLE && src->type_kind == T_INT)
    {
        return true;
    }

    //src union all members have to fit
    if (src->type_kind == T_UNION)
    {
        for (union_elem *e = src->members; e != NULL; e = e->next)
        {
            if (!type_compatible(target, e->union_type))
            {
                return false;
            }

            //int member of union cannot be converted to double
            if (e->union_type->type_kind == T_INT && !sem_has_kind(target, T_INT) && !sem_has_kind(target, T_ANY))
            {
                return false;
            }
        }
        return true;
    }

    //target union src has to fit some member
    if (target->type_kind == T_UNION)
    {
        for (union_elem *e = target->members; e != NULL; e = e->next)
        {
            if (type_compatible(e->union_type, src))
            {
                return true;
            }
        }
    }
    return false;
}

static bool sem_has_kind(type_t *t, type_kind_t k){

    if (t->type_kind == k)
    {
        return true;
    }

    //check if type in union
    if (t->type_kind == T_UNION)
    {
        for (union_elem *e = t->members; e != NULL; e = e->next)
        {
            if (sem_has_kind(e->union_type, k))
            {
                return true;
            }
        }
    }
    return false;
}

static bool type_equal(type_t *a, type_t *b){
    if (a == NULL || b == NULL)
    {
        return false;
    }
    if (a->type_kind == T_UNION && b->type_kind == T_UNION)
    {
        return union_has(a, b) && union_has(b, a);
    }
    if (a->type_kind != b->type_kind)
    {
        return false;
    }
    if (a->type_kind == T_CLASS)
    {
        if (a->class_name == NULL || b->class_name == NULL)
        {
            return false;
        }
        return strcmp(a->class_name, b->class_name) == 0;
    }
    return true;
}

static bool union_has(type_t *u, type_t *t){
    if (t->type_kind == T_UNION)
    {
        for (union_elem *e = t->members; e != NULL; e = e->next)
        {
            if (!union_has(u, e->union_type))
            {
                return false;
            }
        }
        return true;
    }
    for (union_elem *e = u->members; e != NULL; e = e->next)
    {
        if (e->union_type->type_kind == T_UNION)
        {
            if (union_has(e->union_type, t))
            {
                return true;
            }
        }
        else if (type_equal(e->union_type, t))
        {
            return true;
        }
    }
    return false;
}

/** 
 * AI - Generated
 * Model: Claude
 * Prompt:
 * i need a function that takes a type_t and replaces all type alliases with real types
 */
static type_t *sem_alias_append(type_t *t){
    
    if (t == NULL)
    {
        return NULL;
    }

    //name of class or alias
    if (t->type_kind == T_CLASS)
    {
        tdata *d = sym_search_global(sym, t->class_name);

        //real class, stays
        if (d == NULL || d->kind != SYM_TYPE_ALIAS)
        {
            return t;
        }

        //alias reached again while resolving it
        if (d->state == STATE_DEFINED)
        {
            exit_error(ERR_UNDEF, "cyclic type alias");
        }

        //alias has aliases
        d->state = STATE_DEFINED;
        type_t *real = sem_alias_append(type_copy(d->type));
        d->state = STATE_KNOWN;

        if (real == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }

        type_free(t);
        return real;
    }

    //union, every member resolved, alias unions appended into this one
    if (t->type_kind == T_UNION)
    {
        type_t *u = type_create(T_UNION);
        if (u == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }

        for (union_elem *e = t->members; e != NULL; e = e->next)
        {
            type_t *m = sem_alias_append(type_copy(e->union_type));
            if (m == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }

            if (m->type_kind == T_UNION)
            {
                //alias was union types appended
                for (union_elem *me = m->members; me != NULL; me = me->next)
                {
                    if (!type_append(u, type_copy(me->union_type)))
                    {
                        exit_error(ERR_INTERNAL, "failed to allocate memory for type");
                    }
                }
                type_free(m);
            }
            else if (!type_append(u, m))
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }
        }

        type_free(t);
        return u;
    }

    //int, double, string
    return t;
}

static type_t *sem_member(ast_t *n){

    type_t *obj = sem_analyze(n->as.member.object);

    if (obj == NULL)
    {
        exit_error(ERR_INTERNAL, "member object without type");
    }

    //only class has attributes
    if (obj->type_kind != T_CLASS || obj->class_name == NULL)
    {
        exit_error(ERR_TYPE, "member access on value that is not a case class");
    }

    //class definition, attributes in params
    tdata *cls = sym_search_global(sym, obj->class_name);

    if (cls == NULL || cls->kind != SYM_CLASS)
    {
        exit_error(ERR_UNDEF, "undefined case class");
    }

    for (param_elem *p = cls->params.head_param; p != NULL; p = p->next_param)
    {
        if (strcmp(p->name, n->name) == 0)
        {
            //type can contain aliases
            type_free(n->type);
            n->type = sem_alias_append(type_copy(p->param_type));
            if (n->type == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }
            return n->type;
        }
    }

    exit_error(ERR_UNDEF, "case class has no such attribute");
    return NULL;
}

static bool sem_pattern(ast_t *pat, type_t *vt){
    
    switch (pat->kind)
    {
    case AST_CASE_SINK:
        return true;

    case AST_CASE_LITERAL:

        //literal has to be possible value
        if (pat->type == NULL)
        {
            exit_error(ERR_INTERNAL, "pattern literal without type");
        }
        if (!type_compatible(vt, pat->type))
        {
            exit_error(ERR_TYPE, "literal pattern does not match type of value");
        }
        break;

   case AST_CASE_TYPED:

        //alias
        pat->type = sem_alias_append(pat->type);

        //value has to possibly be of this type
        bool can_be;
        if (vt->type_kind == T_UNION)
        {
            can_be = union_has(vt, pat->type);
        }
        else
        {
            can_be = type_equal(vt, pat->type);
        }

        if (!can_be)
        {
            exit_error(ERR_TYPE, "typed pattern cannot match type of value");
        }

        //name visible in guard and body
        tdata d = {0};
        d.kind = SYM_VAL;
        d.state = STATE_KNOWN;
        d.type = pat->type;
        sem_shadow_new(pat, &d);

        if (!sym_insert(sym, pat->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert pattern name into symtable");
        }
        break;

    case AST_CASE_CLASS:

        //Name(a, b, ...), class has to be defined (parser may have inserted only placeholder)
        tdata *cls = sym_search_global(sym, pat->name);
        if (cls == NULL || cls->kind != SYM_CLASS || cls->state != STATE_KNOWN)
        {
            exit_error(ERR_UNDEF, "undefined case class in pattern");
        }

        //value has to possibly be this class (the class itself or member of its union)
        type_t ct = { T_CLASS, pat->name, NULL };
        
        bool can_b;
        if (vt->type_kind == T_UNION)
        {
            can_b = union_has(vt, &ct);
        }
        else
        {
            can_b = type_equal(vt, &ct);
        }

        if (!can_b)
        {
            exit_error(ERR_TYPE, "class pattern cannot match type of value");
        }

        //one name for every attribute
        if ((size_t)ast_list_len(pat->as.class.fields) != cls->params.num_of_params)
        {
            exit_error(ERR_ARGS, "wrong number of names in class pattern");
        }

        //names bound to attributes in order, each gets attribute type (aliases replaced)
        param_elem *p = cls->params.head_param;
        for (ast_t *f = pat->as.class.fields; f != NULL; f = f->next)
        {
            type_free(f->type);
            f->type = sem_alias_append(type_copy(p->param_type));
            if (f->type == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }

            //name visible in guard and body, immutable
            tdata d = {0};
            d.kind = SYM_VAL;
            d.state = STATE_KNOWN;
            d.type = f->type;
            sem_shadow_new(f, &d);

            if (!sym_insert(sym, f->name, d))
            {
                exit_error(ERR_INTERNAL, "failed to insert pattern name into symtable");
            }

            f->state = SEM_DONE;
            p = p->next_param;
        }
        break;
    
    default:
        exit_error(ERR_INTERNAL, "unknown pattern");
    }

    pat->state = SEM_DONE;
    return false;
}

static type_t *sem_match(ast_t *n){

    type_t *vt = sem_analyze(n->as.match.value);

    if (vt == NULL)
    {
        exit_error(ERR_INTERNAL, "matched value without type");
    }

    bool exhaustive = false;

    for (ast_t *c = n->as.match.cases; c != NULL; c = c->next)
    {
        //case scope, names from pattern visible in guard and body
        if (!sym_block_in(sym))
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for block");
        }

        bool sink = sem_pattern(c->as.case_node.pattern, vt);

        //guard, Boolean
        if (c->as.case_node.guard != NULL)
        {
            type_t *gt = sem_analyze(c->as.case_node.guard);
            if (gt == NULL)
            {
                exit_error(ERR_INTERNAL, "case guard without type");
            }
            if (gt->type_kind != T_BOOL)
            {
                exit_error(ERR_TYPE, "case guard must be Boolean");
            }
        }

        //_ without guard always matches
        if (sink && c->as.case_node.guard == NULL)
        {
            exhaustive = true;
        }

        if (sem_analyze(c->as.case_node.body) == NULL)
        {
            exit_error(ERR_INTERNAL, "case body without type");
        }

        if (!sym_block_out(sym))
        {
            exit_error(ERR_INTERNAL, "closing block on empty symtable");
        }

        c->state = SEM_DONE;
    }

    if (!exhaustive)
    {
        exit_error(ERR_SEM, "match is not exhaustive (missing case _)");
    }

    //common type of bodies: all same, or Int and Double mixed (Int converted)
    type_t *first = n->as.match.cases->as.case_node.body->type;
    bool all_same = true;
    bool all_numeric = true;
    for (ast_t *c = n->as.match.cases; c != NULL; c = c->next)
    {
        type_t *bt = c->as.case_node.body->type;
        if (!type_equal(first, bt))
        {
            all_same = false;
        }
        if (bt == NULL || !(bt->type_kind == T_INT || bt->type_kind == T_DOUBLE))
        {
            all_numeric = false;
        }
    }

    if (all_same)
    {
        return sem_copy_type(n, first);
    }

    if (!all_numeric)
    {
        exit_error(ERR_TYPE, "branches of match have incompatible types");
    }

    //Int and Double mixed, Int bodies converted
    for (ast_t *c = n->as.match.cases; c != NULL; c = c->next)
    {
        if (c->as.case_node.body->type->type_kind == T_INT)
        {
            c->as.case_node.body = sem_convert(c->as.case_node.body);
        }
    }
    return sem_set_type(n, T_DOUBLE);
}

static type_t *sem_func(ast_t *f){
    
    //recursion
    if (f->state == SEM_WORKING)
    {
        if (f->type == NULL)
        {
            exit_error(ERR_TYPE, "recursive function without explicit return type");
        }
        return f->type;
    }

    f->state = SEM_WORKING;

    //call can start in the middle of other function
    ast_t *saved_function = current_function;
    int saved_block = current_block;

    current_function = f;
    current_block = sym_block_depth(sym);

    //explicit return type
    f->type = sem_alias_append(f->type);


    if (!sym_block_in(sym))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    for (ast_t *p = f->as.func.params; p != NULL; p = p->next)
    {
        p->type = sem_alias_append(p->type);

        tdata d = {0};
        d.kind = SYM_PARAM;
        d.state = STATE_KNOWN;
        d.type = p->type;
        sem_shadow_new(p, &d);

        if (!sym_insert(sym, p->name, d))
        {
            exit_error(ERR_INTERNAL, "failed to insert parameter into symtable");
        }
    }

    //body
    type_t *result = sem_analyze(f->as.func.body);
    if (result == NULL)
    {
        exit_error(ERR_INTERNAL, "function body without type");
    }

    if (f->type == NULL)
    {
        //body ends with if that is neither all Unit nor all return AI help if
        if (result->type_kind == T_UNKNOWN)
        {
            exit_error(ERR_TYPE, "cannot infer return type of function ending with if");
        }

        sem_copy_type(f, result);

        //symtable entry gets known type
        tdata *g = sym_search_global(sym, f->name);
        type_free(g->type);
        g->type = type_copy(f->type);
        if (g->type == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }
        g->state = STATE_KNOWN;
    }
    else if (f->type->type_kind != T_UNIT)
    {
        //check if type is correct
        f->as.func.body = sem_fit(f->type, f->as.func.body, ERR_TYPE, "function body result does not match return type");
    }


    //main check
    if (f->as.func.is_main && f->type->type_kind != T_UNIT)
    {
        exit_error(ERR_TYPE, "main function must return Unit");
    }

    //close parameters block
    if (!sym_block_out(sym))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    current_function = saved_function;
    current_block = saved_block;

    f->state = SEM_DONE;
    return f->type;
}

static type_t *sem_for(ast_t *n){

    type_t *from = sem_analyze(n->as.for_loop.from);
    type_t *to = sem_analyze(n->as.for_loop.to);

    if (from == NULL || to == NULL)
    {
        exit_error(ERR_INTERNAL, "for range without type");
    }

    if (from->type_kind != T_INT || to->type_kind != T_INT)
    {
        exit_error(ERR_TYPE, "for range bounds must be Int");
    }

    //step NULL = default 1
    ast_t *step = n->as.for_loop.step;
    if (step != NULL)
    {
        type_t *st = sem_analyze(step);

        if (st == NULL)
        {
            exit_error(ERR_INTERNAL, "for step without type");
        }

        if (st->type_kind != T_INT)
        {
            exit_error(ERR_TYPE, "for step must be Int");
        }

        //zero step checked for literals 0 or -0
        ast_t *lit = step;

        if (lit->kind == AST_UNOP && lit->as.unop.op == TOK_MINUS)
        {
            lit = lit->as.unop.operand;
        }

        if (lit->kind == AST_LITERAL && lit->as.literal.value.i == 0)
        {
            exit_error(ERR_SEM, "for step cannot be zero");
        }
    }

    if (!sym_block_in(sym))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    //control val
    type_t int_type = { T_INT, NULL, NULL };
    tdata d = {0};
    d.kind = SYM_VAL;
    d.state = STATE_KNOWN;
    d.type = &int_type;
    sem_shadow_new(n, &d);

    if (!sym_insert(sym, n->name, d))
    {
        exit_error(ERR_INTERNAL, "failed to insert loop variable into symtable");
    }

    //guards, each one Boolean
    for (ast_t *g = n->as.for_loop.guards; g != NULL; g = g->next)
    {
        type_t *gt = sem_analyze(g);
        if (gt == NULL)
        {
            exit_error(ERR_INTERNAL, "for guard without type");
        }

        if (gt->type_kind != T_BOOL)
        {
            exit_error(ERR_TYPE, "for guard must be Boolean");
        }
    }

    //body
    if (sem_analyze(n->as.for_loop.body) == NULL)
    {
        exit_error(ERR_INTERNAL, "for body without type");
    }

    if (!sym_block_out(sym))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return sem_set_type(n, T_UNIT);
}

static type_t *sem_if(ast_t *n){

    type_t *cond = sem_analyze(n->as.if_node.cond);

    if (cond->type_kind != T_BOOL)
    {
        exit_error(ERR_TYPE, "if condition must be Boolean");
    }

    if (!sym_block_in(sym))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    type_t *then_t = sem_analyze(n->as.if_node.then_node);

    if (!sym_block_out(sym))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    //missing else = branch with ()
    type_t *else_t = &sem_unit;

    if (n->as.if_node.else_node != NULL)
    {
        if (!sym_block_in(sym))
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for block");
        }

        else_t = sem_analyze(n->as.if_node.else_node);

        if (!sym_block_out(sym))
        {
            exit_error(ERR_INTERNAL, "closing block on empty symtable");
        }
    }

    if (then_t == NULL || else_t == NULL)
    {
        exit_error(ERR_INTERNAL, "if branch without type");
    }

    type_t *result = NULL;

    //has to have same type in blocks
    if (n->as.if_node.is_expr)
    {
        //same types
        if (type_equal(then_t, else_t))
        {
            result = then_t;
        }
        else if (then_t->type_kind == T_INT && else_t->type_kind == T_DOUBLE)
        {
            n->as.if_node.then_node = sem_convert(n->as.if_node.then_node);
            return sem_set_type(n, T_DOUBLE);
        }
        else if (then_t->type_kind == T_DOUBLE && else_t->type_kind == T_INT)
        {
            n->as.if_node.else_node = sem_convert(n->as.if_node.else_node);
            return sem_set_type(n, T_DOUBLE);
        }
        else
        {
            exit_error(ERR_TYPE, "branches of if expression have different types");
        }
    }
    //statement if, result matters only as last statement of function body
    else if (sem_ends_with_return(n))
    {
        result = current_function->type;
    }
    //TODO comment all options wtf
    //if with else whose branches have same type is used as value
    else if (n->as.if_node.else_node != NULL && type_equal(then_t, else_t))
    {
        result = then_t;
    }
    else if (n->as.if_node.else_node != NULL && then_t->type_kind == T_INT && else_t->type_kind == T_DOUBLE)
    {
        n->as.if_node.then_node = sem_convert(n->as.if_node.then_node);
        return sem_set_type(n, T_DOUBLE);
    }
    else if (n->as.if_node.else_node != NULL && then_t->type_kind == T_DOUBLE && else_t->type_kind == T_INT)
    {
        n->as.if_node.else_node = sem_convert(n->as.if_node.else_node);
        return sem_set_type(n, T_DOUBLE);
    }
    else if (then_t->type_kind == T_UNIT && else_t->type_kind == T_UNIT)
    {
        //all branches Unit = Unit
        return sem_set_type(n, T_UNIT);
    }
    else
    {
        //mixed branches, no usable value (fits only explicit Unit function)
        return sem_set_type(n, T_UNKNOWN);
    }

    return sem_copy_type(n, result);
}

static type_t *sem_type_def(ast_t *n){
    if (n->kind == AST_TYPE_DEF)
    {
        tdata *d = sym_search_global(sym, n->name);
        if (d == NULL || d->kind != SYM_TYPE_ALIAS)
        {
            exit_error(ERR_INTERNAL, "type alias missing in symtable");
        }

        //checked even if never used
        n->type = sem_alias_append(n->type);
        if (n->type == NULL)
        {
            exit_error(ERR_INTERNAL, "type alias without type");
        }

        //symtable keeps copy
        type_t *resolved = type_copy(n->type);
        if (resolved == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }
        type_free(d->type);
        d->type = resolved;
    }
    else
    {
        //case class
        for (ast_t *p = n->as.class_def.params; p != NULL; p = p->next)
        {
            p->type = sem_alias_append(p->type);
            if (p->type == NULL)
            {
                exit_error(ERR_INTERNAL, "class attribute without type");
            }
            p->state = SEM_DONE;
        }

        
        type_t *t = sem_set_type(n, T_CLASS);

        t->class_name = malloc(strlen(n->name) + 1);
        if (t->class_name == NULL)
        {
            exit_error(ERR_INTERNAL, "failed to allocate memory for type");
        }
        strcpy(t->class_name, n->name);
    }

    n->state = SEM_DONE;
    return &sem_unit;
}

static type_t *sem_assign(ast_t *n){

    type_t *value = sem_analyze(n->as.ass.value);
    if (value == NULL)
    {
        exit_error(ERR_INTERNAL, "assigned value without type");
    }

    tdata *d = sem_lookup(n->name);
    if (d == NULL)
    {
        exit_error(ERR_UNDEF, "assignment to undefined variable");
    }

    //only var rewritable
    if (d->kind != SYM_VAR)
    {
        exit_error(ERR_CONST, "assignment to immutable variable or parameter");
    }

    sem_shadow_use(n, d);

    //type of variable is fixed
    n->as.ass.value = sem_fit(d->type, n->as.ass.value, ERR_TYPE, "assigned value has wrong type");

    //node keeps type of variable
    sem_copy_type(n, d->type);

    //statement has no value
    return &sem_unit;
}

static type_t *sem_while(ast_t *n){

    type_t *cond = sem_analyze(n->as.loop.cond);

    if (cond->type_kind != T_BOOL)
    {
        exit_error(ERR_TYPE, "while condition must be Boolean");
    }

    if (sem_analyze(n->as.loop.body) == NULL)
    {
        exit_error(ERR_INTERNAL, "while body without type");
    }

    //statement has no value
    return sem_set_type(n, T_UNIT);
}

static type_t *sem_return(ast_t *n){

    type_t *ret = current_function->type;

    //return needs explicit ret type
    if (ret == NULL)
    {
        exit_error(ERR_TYPE, "return in function without explicit return type");
    }

    //return without value = ()
    if (n->as.ass.value == NULL)
    {
        if (ret->type_kind != T_UNIT)
        {
            exit_error(ERR_TYPE, "return without value in function not returning Unit");
        }
        return sem_set_type(n, T_UNIT);
    }

    //value checked always (even if discarded)
    type_t *value = sem_analyze(n->as.ass.value);
    if (value == NULL)
    {
        exit_error(ERR_INTERNAL, "return value without type");
    }

    //val has to fit
    if (ret->type_kind != T_UNIT)
    {
        n->as.ass.value = sem_fit(ret, n->as.ass.value, ERR_TYPE, "return value has wrong type");
    }

    return sem_copy_type(n, ret);
}

static bool sem_ends_with_return(ast_t *n){
    if (n == NULL)
    {
        return false;
    }

    switch (n->kind)
    {
    case AST_RETURN:
        return true;

    case AST_BLOCK:
        
        return sem_ends_with_return(ast_list_last(n->as.block.stmts));

    case AST_IF:
        //missing else = branch with () does not end with return
        return n->as.if_node.else_node != NULL && sem_ends_with_return(n->as.if_node.then_node) && sem_ends_with_return(n->as.if_node.else_node);

    default:
        return false;
    }
}

static type_t *sem_val(ast_t *n){
    
    type_t *value = sem_analyze(n->as.ass.value);
    if (value == NULL)
    {
        exit_error(ERR_INTERNAL, "initializer without type");
    }

    if (n->type == NULL)
    {
        //value without usable type
        if (value->type_kind == T_UNKNOWN)
        {
            exit_error(ERR_TYPE, "cannot infer type of variable");
        }

        //no type value sets type
        sem_copy_type(n, value);
    }
    else
    {
        //type given value has to fit
        n->type = sem_alias_append(n->type);
        n->as.ass.value = sem_fit(n->type, n->as.ass.value, ERR_TYPE, "initializer has wrong type");
    }

    tdata d = {0};
    if (n->kind == AST_VAL)
    {
        d.kind = SYM_VAL;
    }
    else
    {
        d.kind = SYM_VAR;
    }
    d.state = STATE_KNOWN;
    d.type = n->type;
    sem_shadow_new(n, &d);

    if (!sym_insert(sym, n->name, d))
    {
        exit_error(ERR_INTERNAL, "failed to insert variable into symtable");
    }

    //statement has no value ret unit
    return &sem_unit;
}

static type_t *sem_call(ast_t *n){

    //arguments first
    for (ast_t *a = n->as.call.args; a != NULL; a = a->next)
    {
        if (sem_analyze(a) == NULL)
        {
            exit_error(ERR_INTERNAL, "argument without type");
        }
    }

    tdata *d = sym_search_global(sym, n->name);

    if (d == NULL || !(d->kind == SYM_FUNC || d->kind == SYM_BUILTIN || d->kind == SYM_CLASS))
    {
        exit_error(ERR_UNDEF, "call of undefined function");
    }

    int argc = ast_list_len(n->as.call.args);
    type_t *result = NULL;

    //ret_owned = result is our copy (has to be freed), else borrowed
    bool ret_owned = false;

    if (d->kind == SYM_FUNC)
    {

        ast_t *f = NULL;
        //finds node
        for (ast_t *d = prog->as.program.defs; d != NULL; d = d->next)
        {
            if (d->kind == AST_FUNC_DEF && strcmp(d->name, n->name) == 0)
            {
                f = d;
            }
        }

        result = sem_func(f);

        if (argc != ast_list_len(f->as.func.params))
        {
            exit_error(ERR_ARGS, "wrong number of arguments");
        }

        //each argument has to fit its parameter (may be converted)
        ast_t **a = &n->as.call.args;
        for (ast_t *p = f->as.func.params; p != NULL; p = p->next)
        {
            *a = sem_fit(p->type, *a, ERR_ARGS, "wrong type of argument");
            a = &(*a)->next;
        }
    }
    else
    {
        //builtin or class, signature from symtable
        if ((size_t)argc != d->params.num_of_params)
        {
            exit_error(ERR_ARGS, "wrong number of arguments");
        }

        ast_t **a = &n->as.call.args;
        for (param_elem *p = d->params.head_param; p != NULL; p = p->next_param)
        {
            //class attribute types can contain aliases (builtins have none)
            type_t *pt = sem_alias_append(type_copy(p->param_type));
            if (pt == NULL)
            {
                exit_error(ERR_INTERNAL, "failed to allocate memory for type");
            }

            *a = sem_fit(pt, *a, ERR_ARGS, "wrong type of argument");
            a = &(*a)->next;
            type_free(pt);
        }

        if (d->kind == SYM_CLASS)
        {
            //constructor, result is the class itself
            result = sem_alias_append(type_copy(d->type));
            ret_owned = true;
        }
        else
        {
            result = d->type;
        }
    }

    if (result == NULL)
    {
        exit_error(ERR_INTERNAL, "call without result type");
    }

    //node has its own copy of result type
    sem_copy_type(n, result);
    if (ret_owned)
    {
        type_free(result);
    }
    return n->type;
}

static type_t *sem_block(ast_t *n){

    if (!sym_block_in(sym))
    {
        exit_error(ERR_INTERNAL, "failed to allocate memory for block");
    }

    //statements
    type_t *last = NULL;

    //last statement is block return type
    for (ast_t *s = n->as.block.stmts; s != NULL; s = s->next)
    {
        last = sem_analyze(s);
    }

    if (last == NULL)
    {
        exit_error(ERR_INTERNAL, "statement without type");
    }

    sem_copy_type(n, last);

    if (!sym_block_out(sym))
    {
        exit_error(ERR_INTERNAL, "closing block on empty symtable");
    }

    return n->type;
}

static type_t *sem_unop(ast_t *n){
    
    type_t *operand = sem_analyze(n->as.unop.operand);

    if (n->as.unop.op == TOK_MINUS)
    {
        if (operand == NULL || !(operand->type_kind == T_INT || operand->type_kind == T_DOUBLE))
        {
            exit_error(ERR_TYPE, "unary minus needs Int or Double operand");
        }
        return sem_set_type(n, operand->type_kind);
    }

    //bool
    if (n->as.unop.op == TOK_NOT)
    {
        if ( operand == NULL || operand->type_kind != T_BOOL)
        {
            exit_error(ERR_TYPE, "negation needs Boolean operand");
        }
        return sem_set_type(n, T_BOOL);
    }

    exit_error(ERR_INTERNAL, "unknown unary operator");
    return NULL;
}

static type_t *sem_binop(ast_t *n){

    
    type_t *left = sem_analyze(n->as.binop.left);
    type_t *right = sem_analyze(n->as.binop.right);
    tok_name_t op = n->as.binop.op;

    //+ - * /
    if (op == TOK_PLUS || op == TOK_MINUS || op == TOK_STAR || op == TOK_DIV)
    {
        //str + str
        if (op == TOK_PLUS && left->type_kind == T_STRING && right->type_kind == T_STRING)
        {
            return sem_set_type(n, T_STRING);
        }

        //int op int = int
        if (left->type_kind == T_INT && right->type_kind == T_INT)
        {
            return sem_set_type(n, T_INT);
        }

        //double = double
        if (sem_numeric_pair(n))
        {
            return sem_set_type(n, T_DOUBLE);
        }

        exit_error(ERR_TYPE, "wrong operand types in arithmetic operation");
    }

    //< <= > >= numbers or strings
    if (op == TOK_LESS || op == TOK_LESS_EQ || op == TOK_GREATER || op == TOK_GREATER_EQ)
    {
        if (left->type_kind == T_STRING && right->type_kind == T_STRING)
        {
            return sem_set_type(n, T_BOOL);
        }
        if (sem_numeric_pair(n))
        {
            return sem_set_type(n, T_BOOL);
        }

        exit_error(ERR_TYPE, "wrong operand types in relational operation");
    }

    //== != two numbers or same types
    if (op == TOK_EQUALS || op == TOK_NOT_EQ)
    {
        if (sem_numeric_pair(n))
        {
            return sem_set_type(n, T_BOOL);
        }
        if (type_equal(left, right))
        {
            return sem_set_type(n, T_BOOL);
        }

        exit_error(ERR_TYPE, "comparing values of different types");
    }

    //&& || two bool
    if (op == TOK_AND || op == TOK_OR_2)
    {
        if (left->type_kind == T_BOOL && right->type_kind == T_BOOL)
        {
            return sem_set_type(n, T_BOOL);
        }

        exit_error(ERR_TYPE, "logical operation needs Boolean operands");
    }

    exit_error(ERR_INTERNAL, "unknown binary operator");
    return NULL;
}

static type_t *sem_id(ast_t *n){

    tdata *d = sem_lookup(n->name);

    //variables and params
    if (d == NULL || !(d->kind == SYM_VAR || d->kind == SYM_VAL || d->kind == SYM_PARAM))
    {
        exit_error(ERR_UNDEF, "undefined variable");
    }

    sem_shadow_use(n, d);
    return sem_copy_type(n, d->type);
}

static type_t *sem_analyze(ast_t *n){
    
    //skip
    if (n->state == SEM_DONE)
    {
        return n->type;
    }

    type_t *t = NULL;

    switch (n->kind)
    {
    case AST_LITERAL:
        //Int, Double, String, Boolean
        if (n->type == NULL)
        {
            exit_error(ERR_INTERNAL, "literal without type");
        }
        t = n->type;
        break;
    
    case AST_ID:
        t = sem_id(n);
        break;

    case AST_BINOP:
        t = sem_binop(n);
        break;

    case AST_UNOP:
        t = sem_unop(n);
        break;

    case AST_BLOCK:
        t = sem_block(n);
        break;

    case AST_CALL:
        t = sem_call(n);
        break;

    case AST_FUNC_DEF:
        return sem_func(n);
    
    case AST_VAL:
    case AST_VAR:
        t = sem_val(n);
        break;
    
    case AST_RETURN:
        t = sem_return(n);
        break;
    
    case AST_ASSIGN:
        t = sem_assign(n);
        break;

    case AST_WHILE:
        t = sem_while(n);
        break;

    case AST_IF:
        t = sem_if(n);
        break;

    case AST_FOR:
        t = sem_for(n);
        break;

    case AST_MEMBER:
        t = sem_member(n);
        break;

    case AST_MATCH:
        t = sem_match(n);
        break;

    case AST_TYPE_DEF:
    case AST_CLASS_DEF:
        t = sem_type_def(n);
        break;

    default:
        break;
    }

    n->state = SEM_DONE;
    return t;
}

void sem_analysis(ast_t *p, tstack *s){
    prog = p;
    sym = s;
    current_function = NULL;
    shadow_cnt = 0;
    current_block = sym_block_depth(s);

    //type aliases and case classes first, functions use their resolved types
    for (ast_t *d = p->as.program.defs; d != NULL; d = d->next)
    {
        if (d->kind == AST_TYPE_DEF || d->kind == AST_CLASS_DEF)
        {
            sem_analyze(d);
        }
    }

    //start from main
    for (ast_t *d = p->as.program.defs; d != NULL; d = d->next)
    {
        if (d->kind == AST_FUNC_DEF && d->as.func.is_main)
        {
            sem_analyze(d);
        }
    }

    //functions not reached from main are checked too (spec: checks apply to unreachable code)
    for (ast_t *d = p->as.program.defs; d != NULL; d = d->next)
    {
        if (d->kind == AST_FUNC_DEF && d->state == SEM_UNCHECKED)
        {
            sem_analyze(d);
        }
    }
}