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
    RUN(test_dispose);
    return SUMMARY();
}
