/*
 * test_type.c - testy modulu typov (sym_type.h)
 * Linkuje sa iba so sym_type.c.
 */
#include <stdlib.h>
#include "sym_type.h"
#include "test_utils.h"

/* pomocna: vytvori typ triedy s menom (sym_type.h zatial nema type_create_class) */
static type_t *mk_class(const char *name)
{
    type_t *t = type_create(T_CLASS);
    t->class_name = malloc(strlen(name) + 1);
    strcpy(t->class_name, name);
    return t;
}

/* pomocna: prida typ `m` na koniec zjednotenia `u` (prevezme ho) */
static void add_member(type_t *u, type_t *m)
{
    union_elem *e = malloc(sizeof *e);
    e->union_type = m;
    e->next = NULL;
    union_elem **p = &u->members;
    while (*p) p = &(*p)->next;
    *p = e;
}

static int member_count(type_t *u)
{
    int n = 0;
    for (union_elem *e = u->members; e; e = e->next) n++;
    return n;
}

static void test_create_basic(void)
{
    type_kind_t kinds[] = {T_UNKNOWN, T_INT, T_DOUBLE, T_STRING, T_UNIT, T_BOOL, T_ANY};
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        type_t *t = type_create(kinds[i]);
        CHECK(t != NULL);
        if (!t) continue;
        CHECK(t->type_kind == kinds[i]);
        CHECK(t->class_name == NULL);
        CHECK(t->members == NULL);
        type_free(t);
    }
}

static void test_free_null(void)
{
    type_free(NULL);            /* nesmie spadnut */
    CHECK(1);
}

static void test_copy_null(void)
{
    CHECK(type_copy(NULL) == NULL);
}

static void test_copy_basic(void)
{
    type_t *a = type_create(T_STRING);
    type_t *b = type_copy(a);
    CHECK(b != NULL);
    CHECK(b != a);                          /* nova pamat, nie ten isty pointer */
    CHECK(b && b->type_kind == T_STRING);
    CHECK(b && b->class_name == NULL);
    CHECK(b && b->members == NULL);
    type_free(a);
    type_free(b);
}

static void test_copy_class(void)
{
    type_t *a = mk_class("Point");
    type_t *b = type_copy(a);
    CHECK(b != NULL);
    if (!b) { type_free(a); return; }
    CHECK(b->type_kind == T_CLASS);
    CHECK(b->class_name != NULL);
    CHECK(b->class_name != a->class_name);  /* meno sa musi skopirovat */
    CHECK(b->class_name && strcmp(b->class_name, "Point") == 0);
    type_free(a);                           /* kopia musi prezit original */
    CHECK(strcmp(b->class_name, "Point") == 0);
    type_free(b);
}

static void test_copy_long_class_name(void)
{
    char name[201];
    memset(name, 'A', 200);
    name[200] = '\0';
    type_t *a = mk_class(name);
    type_t *b = type_copy(a);
    CHECK(b && b->class_name && strlen(b->class_name) == 200);
    CHECK(b && b->class_name && strcmp(b->class_name, name) == 0);
    type_free(a);
    type_free(b);
}

/* Int | Point | String */
static void test_copy_union(void)
{
    type_t *u = type_create(T_UNION);
    add_member(u, type_create(T_INT));
    add_member(u, mk_class("Point"));
    add_member(u, type_create(T_STRING));

    type_t *c = type_copy(u);
    CHECK(c != NULL);
    if (!c) { type_free(u); return; }
    CHECK(c->type_kind == T_UNION);
    CHECK(member_count(c) == 3);
    CHECK(c->members != u->members);       /* vlastny zoznam */

    /* poradie zachovane a clenovia su hlboke kopie */
    union_elem *e = c->members, *o = u->members;
    type_kind_t expect[] = {T_INT, T_CLASS, T_STRING};
    for (int i = 0; i < 3 && e && o; i++, e = e->next, o = o->next) {
        CHECK(e->union_type != o->union_type);
        CHECK(e->union_type->type_kind == expect[i]);
    }

    type_free(u);                           /* original prec */
    CHECK(c->members->next->union_type->class_name != NULL);
    CHECK(strcmp(c->members->next->union_type->class_name, "Point") == 0);
    type_free(c);
}

static void test_copy_empty_union(void)
{
    type_t *u = type_create(T_UNION);
    type_t *c = type_copy(u);
    CHECK(c && c->type_kind == T_UNION);
    CHECK(c && c->members == NULL);
    type_free(u);
    type_free(c);
}

/* kopia kopie: nic sa nesmie zdielat (overi ASan pri free) */
static void test_copy_of_copy(void)
{
    type_t *u = type_create(T_UNION);
    add_member(u, mk_class("A"));
    add_member(u, type_create(T_DOUBLE));
    type_t *c1 = type_copy(u);
    type_t *c2 = type_copy(c1);
    type_free(u);
    type_free(c1);
    CHECK(c2 && member_count(c2) == 2);
    CHECK(c2 && strcmp(c2->members->union_type->class_name, "A") == 0);
    type_free(c2);
}

int main(void)
{
    printf("== Testy typov ==\n");
    RUN(test_create_basic);
    RUN(test_free_null);
    RUN(test_copy_null);
    RUN(test_copy_basic);
    RUN(test_copy_class);
    RUN(test_copy_long_class_name);
    RUN(test_copy_union);
    RUN(test_copy_empty_union);
    RUN(test_copy_of_copy);
    return SUMMARY();
}
