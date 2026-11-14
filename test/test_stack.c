/*
 * test_stack.c - testy zasobnika blokov (sym_stack.h)
 * Linkuje sa so sym_type.c, sym_tree.c a sym_stack.c.
 */
#include <stdlib.h>
#include "sym_stack.h"
#include "test_utils.h"
#include "tree_helpers.h"

/* vlozi symbol do stromu na vrchole zasobnika */
static void top_ins(tstack *s, char *k, sym_kind_t kind, type_kind_t tk)
{
    tnode **top = stack_top(s);
    if (top) tree_ins(top, k, kind, tk);
}

static void test_init(void)
{
    tstack s;
    s.topElem = (tstackelem *)0x1;
    stack_init(&s);
    CHECK(s.topElem == NULL);
    CHECK(stack_depth(&s) == 0);
    CHECK(stack_top(&s) == NULL);
    CHECK(stack_search(&s, "x") == NULL);
}

static void test_push_creates_empty_tree(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    CHECK(stack_depth(&s) == 1);
    tnode **top = stack_top(&s);
    CHECK(top != NULL);
    CHECK(top && *top == NULL);
    stack_dispose(&s);
}

static void test_depth(void)
{
    tstack s;
    stack_init(&s);
    for (int i = 1; i <= 5; i++) {
        stack_push(&s);
        CHECK(stack_depth(&s) == i);
    }
    for (int i = 4; i >= 0; i--) {
        stack_pop(&s);
        CHECK(stack_depth(&s) == i);
    }
    stack_dispose(&s);
}

static void test_top_is_newest(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    top_ins(&s, "global", SYM_FUNC, T_UNIT);
    tnode **first = stack_top(&s);

    stack_push(&s);
    tnode **second = stack_top(&s);
    CHECK(second != first);
    CHECK(second && *second == NULL);

    stack_pop(&s);
    CHECK(stack_depth(&s) == 1);
    CHECK(stack_top(&s) && *stack_top(&s) &&
          strcmp((*stack_top(&s))->key, "global") == 0);
    stack_dispose(&s);
}

static void test_search_all_scopes(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s); top_ins(&s, "a", SYM_VAR, T_INT);
    stack_push(&s); top_ins(&s, "b", SYM_VAR, T_DOUBLE);
    stack_push(&s); top_ins(&s, "c", SYM_VAR, T_STRING);

    CHECK(data_is(stack_search(&s, "a"), SYM_VAR, T_INT));
    CHECK(data_is(stack_search(&s, "b"), SYM_VAR, T_DOUBLE));
    CHECK(data_is(stack_search(&s, "c"), SYM_VAR, T_STRING));
    CHECK(stack_search(&s, "d") == NULL);
    stack_dispose(&s);
}

static void test_shadowing(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s); top_ins(&s, "x", SYM_VAR, T_INT);
    stack_push(&s); top_ins(&s, "x", SYM_VAL, T_STRING);

    CHECK(data_is(stack_search(&s, "x"), SYM_VAL, T_STRING));   /* vnutorny */
    stack_pop(&s);
    CHECK(data_is(stack_search(&s, "x"), SYM_VAR, T_INT));      /* vonkajsi */
    stack_dispose(&s);
}

static void test_pop_removes_scope_symbols(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    stack_push(&s);
    for (int i = 0; i < 20; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "l%d", i);
        top_ins(&s, buf, SYM_VAR, T_INT);
    }
    CHECK(stack_search(&s, "l7") != NULL);
    stack_pop(&s);                         /* uvolni cely strom (ASan) */
    CHECK(stack_search(&s, "l7") == NULL);
    CHECK(stack_depth(&s) == 1);
    stack_dispose(&s);
}

/* aj posledny blok sa musi dat odstranit */
static void test_many_push_pop(void)
{
    tstack s;
    stack_init(&s);
    for (int i = 0; i < 1000; i++) {
        stack_push(&s);
        top_ins(&s, "v", SYM_VAR, (i % 2) ? T_INT : T_DOUBLE);
    }
    CHECK(stack_depth(&s) == 1000);
    CHECK(data_is(stack_search(&s, "v"), SYM_VAR, T_INT));        /* i = 999 */
    for (int i = 999; i > 0; i--) {
        stack_pop(&s);
        CHECK(data_is(stack_search(&s, "v"), SYM_VAR, ((i - 1) % 2) ? T_INT : T_DOUBLE));
    }
    stack_pop(&s);
    CHECK(s.topElem == NULL);
    CHECK(stack_search(&s, "v") == NULL);
    stack_dispose(&s);
}

/* hladanie iba v najspodnejsom (globalnom) bloku */
static void test_search_global(void)
{
    tstack s;
    stack_init(&s);
    CHECK(stack_search_global(&s, "x") == NULL);           /* prazdny zasobnik */

    stack_push(&s);                                        /* globalny blok */
    top_ins(&s, "Point", SYM_CLASS, T_CLASS);
    top_ins(&s, "f", SYM_FUNC, T_INT);
    CHECK(data_is(stack_search_global(&s, "f"), SYM_FUNC, T_INT));

    stack_push(&s);                                        /* lokalny blok */
    top_ins(&s, "Point", SYM_VAL, T_STRING);               /* zatieni globalne meno */
    top_ins(&s, "local", SYM_VAR, T_INT);
    stack_push(&s);                                        /* prazdny vnoreny blok */

    CHECK(data_is(stack_search_global(&s, "Point"), SYM_CLASS, T_CLASS));
    CHECK(data_is(stack_search(&s, "Point"), SYM_VAL, T_STRING));
    CHECK(stack_search_global(&s, "local") == NULL);       /* lokalne sa nehlada */
    CHECK(stack_search_global(&s, "nic") == NULL);
    stack_dispose(&s);
}

/* stack_push a stack_pop vracaju, ci sa operacia podarila */
static void test_push_pop_return_values(void)
{
    tstack s;
    stack_init(&s);
    CHECK(stack_pop(&s) == false);                         /* prazdny zasobnik */
    CHECK(s.topElem == NULL);

    CHECK(stack_push(&s) == true);
    CHECK(stack_push(&s) == true);
    CHECK(stack_depth(&s) == 2);

    CHECK(stack_pop(&s) == true);
    CHECK(stack_pop(&s) == true);                          /* aj posledny blok */
    CHECK(stack_depth(&s) == 0);
    CHECK(stack_pop(&s) == false);                         /* uz nic nie je */
    CHECK(stack_depth(&s) == 0);
    stack_dispose(&s);
}

/* stack_search_block hlada iba vo vrchnom bloku */
static void test_search_block(void)
{
    tstack s;
    stack_init(&s);
    CHECK(stack_search_block(&s, "x") == NULL);            /* prazdny zasobnik */

    stack_push(&s);
    top_ins(&s, "outer", SYM_VAR, T_INT);
    top_ins(&s, "x", SYM_VAR, T_INT);
    CHECK(data_is(stack_search_block(&s, "outer"), SYM_VAR, T_INT));

    stack_push(&s);                                        /* novy prazdny blok */
    CHECK(stack_search_block(&s, "outer") == NULL);        /* vonkajsi blok sa nehlada */
    CHECK(stack_search(&s, "outer") != NULL);              /* ale stack_search ho najde */

    top_ins(&s, "x", SYM_VAL, T_STRING);                   /* zatienenie */
    CHECK(data_is(stack_search_block(&s, "x"), SYM_VAL, T_STRING));
    CHECK(stack_search_block(&s, "nic") == NULL);

    stack_pop(&s);
    CHECK(data_is(stack_search_block(&s, "x"), SYM_VAR, T_INT));
    stack_dispose(&s);
}

/* pomocna: vlozi do globalneho bloku cez stack_insert_global, svoj typ uvolni */
static bool global_ins(tstack *s, char *k, sym_kind_t kind, type_kind_t tk)
{
    type_t *t = type_create(tk);
    bool ok = stack_insert_global(s, k, mk_data(kind, t));
    type_free(t);
    return ok;
}

/* stack_insert_global vklada do najspodnejsieho bloku, aj ked su otvorene dalsie */
static void test_insert_global(void)
{
    tstack s;
    stack_init(&s);
    CHECK(global_ins(&s, "f", SYM_FUNC, T_INT) == false);  /* prazdny zasobnik */

    stack_push(&s);                                        /* globalny blok */
    CHECK(global_ins(&s, "first", SYM_FUNC, T_UNIT) == true);   /* prazdny strom */
    stack_push(&s);
    stack_push(&s);                                        /* 3 bloky */

    CHECK(global_ins(&s, "f", SYM_FUNC, T_INT) == true);
    CHECK(stack_depth(&s) == 3);                           /* nevznikol novy blok */
    CHECK(data_is(stack_search_global(&s, "f"), SYM_FUNC, T_INT));
    CHECK(stack_search_block(&s, "f") == NULL);            /* nie je vo vrchnom bloku */
    CHECK(data_is(stack_search(&s, "first"), SYM_FUNC, T_UNIT));

    /* duplicita v globalnom bloku: false a povodny symbol ostane */
    CHECK(global_ins(&s, "f", SYM_VAR, T_STRING) == false);
    CHECK(data_is(stack_search_global(&s, "f"), SYM_FUNC, T_INT));

    /* rovnake meno v lokalnom bloku nevadi globalnemu vlozeniu */
    top_ins(&s, "g", SYM_VAR, T_INT);
    CHECK(global_ins(&s, "g", SYM_FUNC, T_DOUBLE) == true);
    CHECK(data_is(stack_search(&s, "g"), SYM_VAR, T_INT));        /* lokalne zatieni */
    CHECK(data_is(stack_search_global(&s, "g"), SYM_FUNC, T_DOUBLE));

    /* vela vlozeni -> rotacie, koren globalneho stromu sa musi ukladat */
    for (int i = 0; i < 100; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "h%03d", i);
        CHECK(global_ins(&s, buf, SYM_FUNC, T_INT) == true);
    }
    tstackelem *bottom = s.topElem;
    while (bottom->nextElem) bottom = bottom->nextElem;
    CHECK(tree_count(bottom->stack_elem_data) == 103);
    CHECK(tree_valid(bottom->stack_elem_data));
    CHECK(data_is(stack_search_global(&s, "h042"), SYM_FUNC, T_INT));

    /* symbol prezije zatvorenie vnutornych blokov */
    stack_pop(&s);
    stack_pop(&s);
    CHECK(stack_depth(&s) == 1);
    CHECK(data_is(stack_search_block(&s, "f"), SYM_FUNC, T_INT));
    stack_dispose(&s);                                     /* ASan: nic neunikne */
}

static void test_dispose(void)
{
    tstack s;
    stack_init(&s);
    stack_dispose(&s);                     /* prazdny - nesmie spadnut */
    CHECK(s.topElem == NULL);

    for (int i = 0; i < 5; i++) {
        stack_push(&s);
        top_ins(&s, "a", SYM_VAR, T_INT);
        top_ins(&s, "b", SYM_VAL, T_STRING);
    }
    stack_dispose(&s);                     /* uvolni vsetky stromy (ASan) */
    CHECK(s.topElem == NULL);
    CHECK(stack_depth(&s) == 0);

    stack_push(&s);                        /* znovu pouzitelny */
    top_ins(&s, "z", SYM_VAR, T_INT);
    CHECK(stack_search(&s, "z") != NULL);
    stack_dispose(&s);
}

int main(void)
{
    printf("== Testy zasobnika ==\n");
    RUN(test_init);
    RUN(test_push_creates_empty_tree);
    RUN(test_depth);
    RUN(test_top_is_newest);
    RUN(test_search_all_scopes);
    RUN(test_shadowing);
    RUN(test_pop_removes_scope_symbols);
    RUN(test_many_push_pop);
    RUN(test_search_global);
    RUN(test_push_pop_return_values);
    RUN(test_search_block);
    RUN(test_insert_global);
    RUN(test_dispose);
    return SUMMARY();
}
