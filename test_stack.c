/*
Project: IFJ/IAL interpret
Tests (this file) was generated via Claude AI
*/
/*
 * test_stack.c - testy zasobnika rozsahov platnosti (stack_*)
 */
#include "test_utils.h"

/* vlozi symbol do stromu na vrchole zasobnika */
static void top_insert(tstack *s, char *k, tdata d)
{
    tnode **top = stack_top(s);
    if (top) *top = sym_insert(*top, k, d);
}

static int stack_depth(tstack *s)
{
    int n = 0;
    for (tstackelem *e = s->topElem; e; e = e->nextElem) n++;
    return n;
}

static void test_init(void)
{
    tstack s;
    s.topElem = (tstackelem *)0x1;
    stack_init(&s);
    CHECK(s.topElem == NULL);
    CHECK(stack_top(&s) == NULL);          /* predpoklad: prazdny -> NULL */
    CHECK(stack_search(&s, "x") == NULL);
}

static void test_push_creates_empty_tree(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    CHECK(s.topElem != NULL);
    CHECK(stack_depth(&s) == 1);
    tnode **top = stack_top(&s);
    CHECK(top != NULL);
    CHECK(top && *top == NULL);
    stack_dispose(&s);
}

static void test_top_is_newest(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    top_insert(&s, "global", mk(VAR, true, 0));
    tnode **first = stack_top(&s);

    stack_push(&s);
    tnode **second = stack_top(&s);
    CHECK(second != first);
    CHECK(second && *second == NULL);
    CHECK(stack_depth(&s) == 2);

    stack_pop(&s);
    CHECK(stack_depth(&s) == 1);
    CHECK(stack_top(&s) && *stack_top(&s) && strcmp((*stack_top(&s))->key, "global") == 0);
    stack_dispose(&s);
}

static void test_search_all_scopes(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    top_insert(&s, "a", mk(VAR, true, 1));
    stack_push(&s);
    top_insert(&s, "b", mk(VAR, true, 2));
    stack_push(&s);
    top_insert(&s, "c", mk(VAR, true, 3));

    CHECK(data_eq(stack_search(&s, "a"), mk(VAR, true, 1)));
    CHECK(data_eq(stack_search(&s, "b"), mk(VAR, true, 2)));
    CHECK(data_eq(stack_search(&s, "c"), mk(VAR, true, 3)));
    CHECK(stack_search(&s, "d") == NULL);
    stack_dispose(&s);
}

static void test_shadowing(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    top_insert(&s, "x", mk(VAR, true, 1));
    stack_push(&s);
    top_insert(&s, "x", mk(CONSTANT, true, 2));

    /* vnutorny rozsah ma prednost */
    CHECK(data_eq(stack_search(&s, "x"), mk(CONSTANT, true, 2)));
    stack_pop(&s);
    /* po pop sa vrati vonkajsi */
    CHECK(data_eq(stack_search(&s, "x"), mk(VAR, true, 1)));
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
        top_insert(&s, buf, mk(VAR, false, i));
    }
    CHECK(stack_search(&s, "l7") != NULL);
    stack_pop(&s);                /* musi uvolnit cely strom (valgrind) */
    CHECK(stack_search(&s, "l7") == NULL);
    CHECK(stack_depth(&s) == 1);
    stack_dispose(&s);
}

static void test_many_push_pop(void)
{
    tstack s;
    stack_init(&s);
    for (int i = 0; i < 1000; i++) {
        stack_push(&s);
        top_insert(&s, "v", mk(VAR, false, i));
    }
    CHECK(stack_depth(&s) == 1000);
    CHECK(data_eq(stack_search(&s, "v"), mk(VAR, false, 999)));
    for (int i = 999; i > 0; i--) {
        stack_pop(&s);
        CHECK(data_eq(stack_search(&s, "v"), mk(VAR, false, i - 1)));
    }
    stack_pop(&s);
    CHECK(s.topElem == NULL);
    CHECK(stack_search(&s, "v") == NULL);
    stack_dispose(&s);
}

static void test_dispose(void)
{
    tstack s;
    stack_init(&s);
    stack_dispose(&s);           /* prazdny - nesmie spadnut */
    CHECK(s.topElem == NULL);

    for (int i = 0; i < 5; i++) {
        stack_push(&s);
        top_insert(&s, "a", mk(VAR, false, i));
        top_insert(&s, "b", mk(VAR, false, i));
    }
    stack_dispose(&s);           /* musi uvolnit vsetky stromy (valgrind) */
    CHECK(s.topElem == NULL);
    CHECK(stack_search(&s, "a") == NULL);

    /* zasobnik je po dispose znovu pouzitelny */
    stack_push(&s);
    top_insert(&s, "z", mk(VAR, false, 0));
    CHECK(stack_search(&s, "z") != NULL);
    stack_dispose(&s);
}

int main(void)
{
    printf("== Testy zasobnika ==\n");
    RUN(test_init);
    RUN(test_push_creates_empty_tree);
    RUN(test_top_is_newest);
    RUN(test_search_all_scopes);
    RUN(test_shadowing);
    RUN(test_pop_removes_scope_symbols);
    RUN(test_many_push_pop);
    RUN(test_dispose);
    return SUMMARY();
}
