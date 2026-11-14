/*
 * test_table.c - testy fasady tabulky symbolov (sym_table.h)
 * Linkuje sa so vsetkymi styrmi modulmi.
 *
 * Predpoklad (podla komentara v sym_table.h): sym_init vytvori zasobnik
 * a v nom jeden prazdny (globalny) blok.
 */
#include <stdlib.h>
#include "sym_table.h"
#include "test_utils.h"
#include "tree_helpers.h"

/*
 * sym_insert_global je definovana v sym_table.c, ale chyba jej prototyp
 * v sym_table.h. Kym ho tam nepridas, deklaruje ju test sam.
 */
bool sym_insert_global(tstack *s, char *k, tdata d);

/* vlozi symbol cez fasadu: vytvori typ, vlozi, svoj typ uvolni */
static void ins(tstack *s, char *k, sym_kind_t kind, type_kind_t tk)
{
    type_t *t = type_create(tk);
    sym_insert(s, k, mk_data(kind, t));
    type_free(t);
}

static void test_init_opens_global_block(void)
{
    tstack s;
    sym_init(&s);
    CHECK(sym_block_depth(&s) == 1);
    CHECK(sym_search(&s, "x") == NULL);
    sym_dispose(&s);
}

static void test_insert_after_init(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "main", SYM_FUNC, T_UNIT);       /* bez sym_block_in */
    CHECK(data_is(sym_search(&s, "main"), SYM_FUNC, T_UNIT));
    sym_dispose(&s);
}

static void test_insert_many_in_one_block(void)
{
    tstack s;
    sym_init(&s);
    for (int i = 0; i < 200; i++) {          /* nuti rotacie - koren sa meni */
        char buf[8];
        snprintf(buf, sizeof buf, "v%03d", i);
        ins(&s, buf, SYM_VAR, T_INT);
    }
    for (int i = 0; i < 200; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "v%03d", i);
        CHECK(data_is(sym_search(&s, buf), SYM_VAR, T_INT));
    }
    CHECK(tree_count(s.topElem->stack_elem_data) == 200);
    CHECK(tree_valid(s.topElem->stack_elem_data));
    sym_dispose(&s);
}

static void test_blocks_and_depth(void)
{
    tstack s;
    sym_init(&s);
    sym_block_in(&s);
    CHECK(sym_block_depth(&s) == 2);
    sym_block_in(&s);
    CHECK(sym_block_depth(&s) == 3);
    sym_block_out(&s);
    CHECK(sym_block_depth(&s) == 2);
    sym_block_out(&s);
    CHECK(sym_block_depth(&s) == 1);
    sym_dispose(&s);
}

static void test_insert_goes_to_top_block(void)
{
    tstack s;
    sym_init(&s);
    sym_block_in(&s);
    ins(&s, "local", SYM_VAR, T_INT);
    CHECK(sym_search(&s, "local") != NULL);
    sym_block_out(&s);
    CHECK(sym_search(&s, "local") == NULL);   /* zmizlo s blokom */
    sym_dispose(&s);
}

static void test_shadowing(void)
{
    tstack s;
    sym_init(&s);
    sym_block_in(&s);
    ins(&s, "x", SYM_VAR, T_INT);
    sym_block_in(&s);
    ins(&s, "x", SYM_VAL, T_STRING);
    CHECK(data_is(sym_search(&s, "x"), SYM_VAL, T_STRING));
    sym_block_out(&s);
    CHECK(data_is(sym_search(&s, "x"), SYM_VAR, T_INT));
    sym_dispose(&s);
}

static void test_duplicate_in_block(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "f", SYM_FUNC, T_INT);
    ins(&s, "f", SYM_VAR, T_STRING);          /* duplicita v tom istom bloku */
    CHECK(data_is(sym_search(&s, "f"), SYM_FUNC, T_INT));
    CHECK(tree_count(s.topElem->stack_elem_data) == 1);
    sym_dispose(&s);
}

static void test_search_live_pointer(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "run", SYM_FUNC, T_UNIT);
    tdata *d = sym_search(&s, "run");
    CHECK(d != NULL);
    if (d) { d->state = STATE_KNOWN; d->explicit_ret = true; }
    d = sym_search(&s, "run");
    CHECK(d && d->state == STATE_KNOWN && d->explicit_ret);
    sym_dispose(&s);
}

/* ---------------- sym_search_global ---------------- */

static void test_search_global(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "Shape", SYM_TYPE_ALIAS, T_UNION);
    ins(&s, "area", SYM_FUNC, T_INT);

    sym_block_in(&s);
    ins(&s, "Shape", SYM_VAL, T_INT);            /* lokalna premenna s menom typu */
    ins(&s, "tmp", SYM_VAR, T_DOUBLE);
    sym_block_in(&s);

    CHECK(data_is(sym_search_global(&s, "Shape"), SYM_TYPE_ALIAS, T_UNION));
    CHECK(data_is(sym_search(&s, "Shape"), SYM_VAL, T_INT));
    CHECK(data_is(sym_search_global(&s, "area"), SYM_FUNC, T_INT));
    CHECK(sym_search_global(&s, "tmp") == NULL);
    sym_dispose(&s);
}

/* ---------------- sym_add_param ---------------- */

/* pomocna: pridaj parameter so zakladnym typom, svoj typ uvolni */
static bool add_p(tdata *d, char *name, type_kind_t tk)
{
    type_t *t = type_create(tk);
    bool ok = sym_add_param(d, name, t);
    type_free(t);
    return ok;
}

/* n-ty parameter (od 0), NULL ak neexistuje */
static param_elem *nth_param(tdata *d, int n)
{
    param_elem *p = d ? d->params.head_param : NULL;
    while (p && n-- > 0) p = p->next_param;
    return p;
}

static void test_new_symbol_has_no_params(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "f", SYM_FUNC, T_UNIT);
    tdata *f = sym_search(&s, "f");
    CHECK(f && f->params.head_param == NULL);
    CHECK(f && f->params.num_of_params == 0);
    sym_dispose(&s);
}

static void test_add_params_order_and_count(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "subStr", SYM_FUNC, T_STRING);
    tdata *f = sym_search(&s, "subStr");

    char *names[] = {"value", "start", "end", "p4", "p5"};
    type_kind_t kinds[] = {T_STRING, T_INT, T_INT, T_DOUBLE, T_BOOL};
    for (int i = 0; i < 5; i++)                  /* 3. a dalsie: chyba v cykle */
        CHECK(add_p(f, names[i], kinds[i]));

    CHECK(f->params.num_of_params == 5);
    for (int i = 0; i < 5; i++) {
        param_elem *p = nth_param(f, i);
        CHECK(p != NULL);
        if (!p) continue;
        CHECK(strcmp(p->name, names[i]) == 0);
        CHECK(p->param_type && p->param_type->type_kind == kinds[i]);
    }
    CHECK(nth_param(f, 5) == NULL);              /* zoznam konci */
    sym_dispose(&s);                             /* uvolni parametre (ASan) */
}

static void test_param_name_and_type_are_copied(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "f", SYM_FUNC, T_UNIT);
    tdata *f = sym_search(&s, "f");

    char buf[8] = "abc";
    type_t *t = type_create(T_STRING);
    CHECK(sym_add_param(f, buf, t));
    strcpy(buf, "zzz");                          /* prepis buffer volajuceho */
    type_free(t);                                /* uvolni typ volajuceho */

    param_elem *p = nth_param(f, 0);
    CHECK(p && p->name != buf);
    CHECK(p && strcmp(p->name, "abc") == 0);
    CHECK(p && p->param_type != t);
    CHECK(p && p->param_type && p->param_type->type_kind == T_STRING);
    sym_dispose(&s);
}

static void test_param_long_name(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "f", SYM_FUNC, T_UNIT);
    tdata *f = sym_search(&s, "f");

    char name[101];
    memset(name, 'p', 100);
    name[100] = '\0';
    CHECK(add_p(f, name, T_INT));                /* odhali strlen(name + 1) */
    param_elem *p = nth_param(f, 0);
    CHECK(p && strlen(p->name) == 100);
    CHECK(p && strcmp(p->name, name) == 0);
    sym_dispose(&s);
}

static void test_param_class_and_union_types(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "describe", SYM_FUNC, T_STRING);
    tdata *f = sym_search(&s, "describe");

    /* p: Point */
    type_t *cls = type_create(T_CLASS);
    cls->class_name = malloc(6);
    strcpy(cls->class_name, "Point");
    CHECK(sym_add_param(f, "p", cls));

    /* v: Int | Point */
    type_t *u = type_create(T_UNION);
    union_elem *e1 = malloc(sizeof *e1), *e2 = malloc(sizeof *e2);
    e1->union_type = type_create(T_INT);
    e2->union_type = type_copy(cls);
    e1->next = e2;
    e2->next = NULL;
    u->members = e1;
    CHECK(sym_add_param(f, "v", u));

    type_free(cls);
    type_free(u);

    param_elem *p0 = nth_param(f, 0), *p1 = nth_param(f, 1);
    CHECK(p0 && p0->param_type && p0->param_type->type_kind == T_CLASS);
    CHECK(p0 && strcmp(p0->param_type->class_name, "Point") == 0);
    CHECK(p1 && p1->param_type && p1->param_type->type_kind == T_UNION);
    CHECK(p1 && p1->param_type->members && p1->param_type->members->next);
    CHECK(p1 && strcmp(p1->param_type->members->next->union_type->class_name, "Point") == 0);
    sym_dispose(&s);
}

/* atributy case class sa ukladaju rovnako ako parametre */
static void test_class_attributes(void)
{
    tstack s;
    sym_init(&s);
    type_t *cls = type_create(T_CLASS);
    cls->class_name = malloc(6);
    strcpy(cls->class_name, "Point");
    sym_insert(&s, "Point", mk_data(SYM_CLASS, cls));
    type_free(cls);

    tdata *c = sym_search_global(&s, "Point");
    CHECK(add_p(c, "x", T_INT));
    CHECK(add_p(c, "y", T_INT));
    CHECK(c && c->params.num_of_params == 2);
    CHECK(nth_param(c, 0) && strcmp(nth_param(c, 0)->name, "x") == 0);
    CHECK(nth_param(c, 1) && strcmp(nth_param(c, 1)->name, "y") == 0);
    sym_dispose(&s);
}

/* parametre v symboloch vnorenych blokov sa uvolnia pri sym_block_out */
static void test_params_freed_on_block_out(void)
{
    tstack s;
    sym_init(&s);
    sym_block_in(&s);
    ins(&s, "local_fn", SYM_FUNC, T_UNIT);
    tdata *f = sym_search(&s, "local_fn");
    CHECK(add_p(f, "a", T_INT));
    CHECK(add_p(f, "b", T_STRING));
    sym_block_out(&s);                           /* ASan: nic nesmie uniknut */
    CHECK(sym_search(&s, "local_fn") == NULL);
    sym_dispose(&s);
}

/* ---------------- sym_block_in / sym_block_out (bool) ---------------- */

static void test_block_in_out_return_values(void)
{
    tstack s;
    sym_init(&s);
    CHECK(sym_block_in(&s) == true);
    CHECK(sym_block_in(&s) == true);
    CHECK(sym_block_depth(&s) == 3);
    CHECK(sym_block_out(&s) == true);
    CHECK(sym_block_out(&s) == true);
    CHECK(sym_block_out(&s) == true);          /* aj globalny blok */
    CHECK(sym_block_depth(&s) == 0);
    CHECK(sym_block_out(&s) == false);         /* nic uz nie je otvorene */
    CHECK(sym_block_depth(&s) == 0);
    sym_dispose(&s);
}

/* ---------------- stav symbolu (sym_state_t) ---------------- */

static void test_symbol_state(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "f", SYM_FUNC, T_UNKNOWN);
    tdata *f = sym_search_global(&s, "f");
    CHECK(f && f->state == STATE_UNKNOWN);     /* vynulovane tdata */

    if (f) f->state = STATE_DEFINED;           /* parametre zname */
    CHECK(sym_search_global(&s, "f")->state == STATE_DEFINED);

    /* odvodeny navratovy typ: stary typ uvolnit, ulozit kopiu noveho */
    if (f) {
        type_t *ret = type_create(T_INT);
        type_free(f->type);
        f->type = type_copy(ret);
        f->state = STATE_KNOWN;
        type_free(ret);
    }
    CHECK(data_is(sym_search_global(&s, "f"), SYM_FUNC, T_INT));
    CHECK(sym_search_global(&s, "f")->state == STATE_KNOWN);
    sym_dispose(&s);                           /* ASan: novy typ sa uvolni */
}

/* ---------------- sym_search_block ---------------- */

static void test_search_block(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "g", SYM_FUNC, T_INT);
    CHECK(data_is(sym_search_block(&s, "g"), SYM_FUNC, T_INT));   /* globalny = vrchny */

    sym_block_in(&s);
    CHECK(sym_search_block(&s, "g") == NULL);  /* uz nie je vo vrchnom bloku */
    CHECK(sym_search(&s, "g") != NULL);

    ins(&s, "x", SYM_VAR, T_INT);
    CHECK(data_is(sym_search_block(&s, "x"), SYM_VAR, T_INT));

    /* typicke pouzitie: kontrola redefinicie pred vlozenim */
    CHECK(sym_search_block(&s, "x") != NULL);  /* x v bloku uz je -> chyba 4 */
    CHECK(sym_search_block(&s, "y") == NULL);  /* y nie je -> mozno vlozit */

    sym_block_in(&s);
    CHECK(sym_search_block(&s, "x") == NULL);  /* vo vnorenom bloku je x volne (zatienenie) */
    sym_dispose(&s);
}

/* ---------------- sym_insert_global ---------------- */

static bool g_ins(tstack *s, char *k, sym_kind_t kind, type_kind_t tk)
{
    type_t *t = type_create(tk);
    bool ok = sym_insert_global(s, k, mk_data(kind, t));
    type_free(t);
    return ok;
}

static void test_insert_global(void)
{
    tstack s;
    sym_init(&s);
    sym_block_in(&s);
    sym_block_in(&s);                          /* sme hlboko v tele */

    CHECK(g_ins(&s, "late", SYM_FUNC, T_STRING) == true);
    CHECK(sym_block_depth(&s) == 3);
    CHECK(data_is(sym_search_global(&s, "late"), SYM_FUNC, T_STRING));
    CHECK(sym_search_block(&s, "late") == NULL);

    CHECK(g_ins(&s, "late", SYM_VAR, T_INT) == false);   /* duplicita */
    CHECK(data_is(sym_search_global(&s, "late"), SYM_FUNC, T_STRING));

    /* parametre sa daju pridat aj symbolu vlozenemu cez sym_insert_global */
    CHECK(add_p(sym_search_global(&s, "late"), "a", T_INT));
    CHECK(sym_search_global(&s, "late")->params.num_of_params == 1);

    sym_block_out(&s);
    sym_block_out(&s);
    CHECK(data_is(sym_search(&s, "late"), SYM_FUNC, T_STRING));  /* prezilo bloky */
    sym_dispose(&s);
}

static void test_insert_global_empty_table(void)
{
    tstack s;
    sym_init(&s);
    sym_block_out(&s);                         /* zavrie aj globalny blok */
    CHECK(g_ins(&s, "x", SYM_FUNC, T_INT) == false);
    sym_dispose(&s);
}

static void test_dispose(void)
{
    tstack s;
    sym_init(&s);
    for (int i = 0; i < 5; i++) {
        sym_block_in(&s);
        ins(&s, "a", SYM_VAR, T_INT);
    }
    sym_dispose(&s);                           /* vsetko uvolnene (ASan) */
    CHECK(s.topElem == NULL);
    CHECK(sym_block_depth(&s) == 0);
}

int main(void)
{
    printf("== Testy fasady (sym_table) ==\n");
    RUN(test_init_opens_global_block);
    RUN(test_insert_after_init);
    RUN(test_insert_many_in_one_block);
    RUN(test_blocks_and_depth);
    RUN(test_insert_goes_to_top_block);
    RUN(test_shadowing);
    RUN(test_duplicate_in_block);
    RUN(test_search_live_pointer);
    RUN(test_search_global);
    RUN(test_new_symbol_has_no_params);
    RUN(test_add_params_order_and_count);
    RUN(test_param_name_and_type_are_copied);
    RUN(test_param_long_name);
    RUN(test_param_class_and_union_types);
    RUN(test_class_attributes);
    RUN(test_params_freed_on_block_out);
    RUN(test_block_in_out_return_values);
    RUN(test_symbol_state);
    RUN(test_search_block);
    RUN(test_insert_global);
    RUN(test_insert_global_empty_table);
    RUN(test_dispose);
    return SUMMARY();
}
