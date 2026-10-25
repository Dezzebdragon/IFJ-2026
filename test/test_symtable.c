/*
Project: IFJ/IAL interpret
Tests (this file) was generated via Claude AI
*/

/*
 * test_combined.c - strom + zasobnik spolu, simulacia toho, co bude robit
 * parser/semanticka analyza pri prechode programom:
 *
 *   func foo(p1, p2)        // dopredna deklaracia, zatial nedefinovana
 *   func main() { ... }
 *   func foo(p1, p2) {      // definicia
 *       var tmp
 *       {                   // vnoreny blok
 *           const p1        // zatienenie parametra
 *           var b0..b99
 *       }
 *   }
 */
#include "test_utils.h"

static void top_insert(tstack *s, char *k, tdata d)
{
    tnode **top = stack_top(s);
    if (top) *top = sym_insert(*top, k, d);
}

static void test_program_simulation(void)
{
    tstack s;
    stack_init(&s);

    /* --- globalny rozsah --- */
    stack_push(&s);
    top_insert(&s, "foo", mk(FUNCT, false, 2));
    top_insert(&s, "main", mk(FUNCT, true, 0));
    CHECK(data_eq(stack_search(&s, "foo"), mk(FUNCT, false, 2)));

    /* --- telo foo --- */
    stack_push(&s);
    top_insert(&s, "p1", mk(VAR, true, 0));
    top_insert(&s, "p2", mk(VAR, true, 0));
    top_insert(&s, "tmp", mk(VAR, false, 0));

    /* z vnutra funkcie vidime globalne funkcie (rekurzia, volanie main) */
    CHECK(data_eq(stack_search(&s, "foo"), mk(FUNCT, false, 2)));
    CHECK(data_eq(stack_search(&s, "main"), mk(FUNCT, true, 0)));
    CHECK(data_eq(stack_search(&s, "p1"), mk(VAR, true, 0)));

    /* globalny strom sa nezmenil vkladanim do lokalneho */
    CHECK(s.topElem && s.topElem->nextElem);
    if (s.topElem && s.topElem->nextElem)
        CHECK(tree_count(s.topElem->nextElem->stack_elem_data) == 2);

    /* --- vnoreny blok --- */
    stack_push(&s);
    top_insert(&s, "p1", mk(CONSTANT, true, 0));
    for (int i = 0; i < 100; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "b%02d", i);  /* vzostupne -> nuti rotacie */
        top_insert(&s, buf, mk(VAR, false, i));
    }
    CHECK(data_eq(stack_search(&s, "p1"), mk(CONSTANT, true, 0)));
    CHECK(data_eq(stack_search(&s, "p2"), mk(VAR, true, 0)));
    CHECK(data_eq(stack_search(&s, "b42"), mk(VAR, false, 42)));
    CHECK(stack_top(&s) && tree_count(*stack_top(&s)) == 101);
    CHECK(stack_top(&s) && tree_valid(*stack_top(&s)));

    /* inicializacia premennej cez pointer zo stack_search musi pretrvat */
    tdata *tmp = stack_search(&s, "tmp");
    CHECK(tmp != NULL);
    if (tmp) tmp->defined = true;

    /* --- koniec bloku --- */
    stack_pop(&s);
    CHECK(data_eq(stack_search(&s, "p1"), mk(VAR, true, 0)));   /* tien zmizol */
    CHECK(stack_search(&s, "b42") == NULL);
    CHECK(data_eq(stack_search(&s, "tmp"), mk(VAR, true, 0)));  /* zmena ostala */

    /* --- koniec foo: oznacime ju ako definovanu --- */
    stack_pop(&s);
    CHECK(stack_search(&s, "p1") == NULL);
    CHECK(stack_search(&s, "tmp") == NULL);
    tdata *foo = stack_search(&s, "foo");
    CHECK(foo != NULL);
    if (foo) foo->defined = true;
    CHECK(data_eq(stack_search(&s, "foo"), mk(FUNCT, true, 2)));

    /* duplicitna definicia v rovnakom rozsahu (vysledok nepriradujeme) */
    tnode **g = stack_top(&s);
    if (g) {
        tnode *r = sym_insert(*g, "main", mk(FUNCT, true, 5));
        CHECK(r != NULL);
        CHECK(tree_count(*g) == 2);
        CHECK(data_eq(stack_search(&s, "main"), mk(FUNCT, true, 0)));
    }

    stack_dispose(&s);
    CHECK(s.topElem == NULL);
}

/* symbol hlboko dole musi byt najdeny cez vela prazdnych rozsahov */
static void test_deep_lookup(void)
{
    tstack s;
    stack_init(&s);
    stack_push(&s);
    top_insert(&s, "deep", mk(CONSTANT, true, 7));
    for (int i = 0; i < 200; i++)
        stack_push(&s);
    CHECK(data_eq(stack_search(&s, "deep"), mk(CONSTANT, true, 7)));
    stack_dispose(&s);
}

/* stromy vo viacerych rozsahoch su nezavisle a vsetky ostanu vyvazene */
static void test_independent_trees(void)
{
    tstack s;
    stack_init(&s);
    for (int scope = 0; scope < 5; scope++) {
        stack_push(&s);
        for (int i = 0; i < 64; i++) {
            char buf[16];
            snprintf(buf, sizeof buf, "s%d_%02d", scope, 63 - i); /* zostupne */
            top_insert(&s, buf, mk(VAR, false, scope * 100 + i));
        }
    }
    int scope = 4;
    for (tstackelem *e = s.topElem; e; e = e->nextElem, scope--) {
        CHECK(tree_count(e->stack_elem_data) == 64);
        CHECK(tree_valid(e->stack_elem_data));
    }
    CHECK(data_eq(stack_search(&s, "s0_00"), mk(VAR, false, 63)));
    CHECK(data_eq(stack_search(&s, "s4_63"), mk(VAR, false, 400)));
    stack_dispose(&s);
}

int main(void)
{
    printf("== Kombinovane testy ==\n");
    RUN(test_program_simulation);
    RUN(test_deep_lookup);
    RUN(test_independent_trees);
    return SUMMARY();
}
