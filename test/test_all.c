/*
 * test_all.c - vsetky moduly dokopy cez fasadu.
 * Simuluje, co bude robit parser pri prechode programom:
 *
 *   case class Point(x: Int, y: Int)
 *   type Shape = Point | Unit
 *   def area(p: Point): Int = ...          // parametre cez sym_add_param
 *   @main def run(): Unit =
 *     var a: Int = 10
 *     val s: Shape = Point(1, 2)
 *     while ... do
 *       val a = "tien"                     // zatienenie
 *       var i0 .. i99                      // vela premennych v bloku
 *     print(a)
 */
#include <stdlib.h>
#include "sym_table.h"
#include "test_utils.h"
#include "tree_helpers.h"

static type_t *mk_class(const char *name)
{
    type_t *t = type_create(T_CLASS);
    t->class_name = malloc(strlen(name) + 1);
    strcpy(t->class_name, name);
    return t;
}

static void add_member(type_t *u, type_t *m)
{
    union_elem *e = malloc(sizeof *e);
    e->union_type = m;
    e->next = NULL;
    union_elem **p = &u->members;
    while (*p) p = &(*p)->next;
    *p = e;
}

/* vlozi symbol s hotovym typom; typ ostava volajucemu */
static void ins_type(tstack *s, char *k, sym_kind_t kind, type_t *t)
{
    sym_insert(s, k, mk_data(kind, t));
}

static void ins(tstack *s, char *k, sym_kind_t kind, type_kind_t tk)
{
    type_t *t = type_create(tk);
    ins_type(s, k, kind, t);
    type_free(t);
}

static void test_program_simulation(void)
{
    tstack s;
    sym_init(&s);

    /* ---------- prvy prechod: globalny blok ---------- */
    type_t *point = mk_class("Point");
    ins_type(&s, "Point", SYM_CLASS, point);

    type_t *shape = type_create(T_UNION);
    add_member(shape, type_copy(point));
    add_member(shape, type_create(T_UNIT));
    ins_type(&s, "Shape", SYM_TYPE_ALIAS, shape);

    ins(&s, "area", SYM_FUNC, T_INT);
    ins(&s, "run", SYM_FUNC, T_UNIT);
    ins(&s, "print", SYM_BUILTIN, T_UNIT);

    /* atributy triedy Point(x: Int, y: Int) */
    type_t *int_t = type_create(T_INT);
    tdata *pt = sym_search_global(&s, "Point");
    CHECK(sym_add_param(pt, "x", int_t));
    CHECK(sym_add_param(pt, "y", int_t));

    /* signatura area(p: Point): Int */
    tdata *area = sym_search_global(&s, "area");
    CHECK(sym_add_param(area, "p", point));

    /* print(value: Any): Unit */
    type_t *any_t = type_create(T_ANY);
    CHECK(sym_add_param(sym_search_global(&s, "print"), "value", any_t));

    tdata *run = sym_search(&s, "run");
    CHECK(run != NULL);
    if (run) { run->state = STATE_KNOWN; run->explicit_ret = true; }

    /* typy, ktore vytvoril "parser", mozu ist prec - tabulka ma kopie */
    type_free(point);
    type_free(shape);
    type_free(int_t);
    type_free(any_t);

    CHECK(pt && pt->params.num_of_params == 2);
    CHECK(area && area->params.num_of_params == 1);
    CHECK(area && area->params.head_param &&
          strcmp(area->params.head_param->param_type->class_name, "Point") == 0);

    CHECK(data_is(sym_search(&s, "Point"), SYM_CLASS, T_CLASS));
    CHECK(data_is(sym_search(&s, "Shape"), SYM_TYPE_ALIAS, T_UNION));
    tdata *sh = sym_search(&s, "Shape");
    CHECK(sh && sh->type->members &&
          strcmp(sh->type->members->union_type->class_name, "Point") == 0);
    CHECK(sh && sh->type->members->next &&
          sh->type->members->next->union_type->type_kind == T_UNIT);

    /* ---------- telo run ---------- */
    CHECK(sym_block_in(&s));
    CHECK(sym_block_depth(&s) == 2);

    ins(&s, "a", SYM_VAR, T_INT);

    /* parameter p z hlavicky sa vlozi do tela ako SYM_PARAM */
    ins(&s, "p", SYM_PARAM, T_CLASS);
    CHECK(data_is(sym_search(&s, "p"), SYM_PARAM, T_CLASS));

    /* lokalna premenna s menom typu nesmie zatienit typ pri hladani typu */
    ins(&s, "Shape", SYM_VAR, T_INT);

    /* val s: Shape = ...  -> parser najde alias v globalnom bloku a skopiruje typ */
    tdata *alias = sym_search_global(&s, "Shape");
    CHECK(data_is(alias, SYM_TYPE_ALIAS, T_UNION));
    type_t *s_type = type_copy(alias ? alias->type : NULL);
    ins_type(&s, "s", SYM_VAL, s_type);
    type_free(s_type);
    CHECK(data_is(sym_search(&s, "s"), SYM_VAL, T_UNION));

    /* z tela vidime globalne funkcie aj triedu */
    CHECK(data_is(sym_search(&s, "area"), SYM_FUNC, T_INT));
    CHECK(data_is(sym_search(&s, "print"), SYM_BUILTIN, T_UNIT));
    CHECK(sym_search(&s, "run") && sym_search(&s, "run")->state == STATE_KNOWN);

    /* redefinicia v tom istom bloku: parser to zisti cez sym_search_block */
    CHECK(sym_search_block(&s, "a") != NULL);         /* var a uz v tele je */
    CHECK(sym_search_block(&s, "area") == NULL);      /* area je globalna, nie v tele */

    /* ---------- vnoreny blok (telo while) ---------- */
    sym_block_in(&s);
    ins(&s, "a", SYM_VAL, T_STRING);                 /* zatienenie */
    for (int i = 0; i < 100; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "i%02d", i);
        ins(&s, buf, SYM_VAR, T_INT);
    }
    CHECK(sym_block_depth(&s) == 3);
    CHECK(data_is(sym_search(&s, "a"), SYM_VAL, T_STRING));
    CHECK(data_is(sym_search(&s, "i42"), SYM_VAR, T_INT));
    CHECK(data_is(sym_search(&s, "s"), SYM_VAL, T_UNION));   /* z nadradeneho */
    CHECK(tree_count(s.topElem->stack_elem_data) == 101);
    CHECK(tree_valid(s.topElem->stack_elem_data));

    /* ---------- koniec while ---------- */
    sym_block_out(&s);
    CHECK(data_is(sym_search(&s, "a"), SYM_VAR, T_INT));     /* tien zmizol */
    CHECK(sym_search(&s, "i42") == NULL);

    /* ---------- koniec run ---------- */
    CHECK(sym_block_out(&s));
    CHECK(sym_block_depth(&s) == 1);
    CHECK(sym_search(&s, "a") == NULL);
    CHECK(sym_search(&s, "s") == NULL);
    CHECK(data_is(sym_search(&s, "Shape"), SYM_TYPE_ALIAS, T_UNION));

    sym_dispose(&s);
    CHECK(s.topElem == NULL);
}

/* symbol hlboko dole musi byt najdeny cez vela prazdnych blokov */
static void test_deep_lookup(void)
{
    tstack s;
    sym_init(&s);
    ins(&s, "deep", SYM_FUNC, T_DOUBLE);
    for (int i = 0; i < 200; i++)
        sym_block_in(&s);
    CHECK(sym_block_depth(&s) == 201);
    CHECK(data_is(sym_search(&s, "deep"), SYM_FUNC, T_DOUBLE));
    sym_dispose(&s);
}

/* stromy v jednotlivych blokoch su nezavisle a vsetky vyvazene */
static void test_independent_trees(void)
{
    tstack s;
    sym_init(&s);
    for (int b = 0; b < 5; b++) {
        sym_block_in(&s);
        for (int i = 0; i < 64; i++) {
            char buf[16];
            snprintf(buf, sizeof buf, "s%d_%02d", b, 63 - i);   /* zostupne */
            ins(&s, buf, SYM_VAR, T_INT);
        }
    }
    int blocks = 0;
    for (tstackelem *e = s.topElem; e && e->nextElem; e = e->nextElem, blocks++) {
        CHECK(tree_count(e->stack_elem_data) == 64);
        CHECK(tree_valid(e->stack_elem_data));
    }
    CHECK(blocks == 5);
    CHECK(sym_search(&s, "s0_00") != NULL);
    CHECK(sym_search(&s, "s4_63") != NULL);
    sym_dispose(&s);
}

int main(void)
{
    printf("== Vsetky moduly dokopy ==\n");
    RUN(test_program_simulation);
    RUN(test_deep_lookup);
    RUN(test_independent_trees);
    return SUMMARY();
}
