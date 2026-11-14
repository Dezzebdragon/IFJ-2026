/*
 * test_tree.c - testy AVL stromu (sym_tree.h)
 * Linkuje sa so sym_type.c a sym_tree.c.
 */
#include <stdlib.h>
#include "sym_tree.h"
#include "test_utils.h"
#include "tree_helpers.h"

static void test_init_empty(void)
{
    tnode *root = (tnode *)0x1;    /* zamerne smeti, init ich musi prepisat */
    sym_tree_init(&root);
    CHECK(root == NULL);
    CHECK(sym_tree_search(root, "x") == NULL);
    CHECK(sym_tree_min(root) == NULL);
}

static void test_create_node(void)
{
    type_t *t = type_create(T_INT);
    tnode *n = sym_create_node("abc", mk_data(SYM_VAR, t));
    CHECK(n != NULL);
    if (n) {
        CHECK(strcmp(n->key, "abc") == 0);
        CHECK(data_is(&n->data, SYM_VAR, T_INT));
        CHECK(n->data.type != t);            /* uzol ma vlastnu kopiu typu */
        CHECK(n->l_ptr == NULL && n->r_ptr == NULL);
    }
    type_free(t);
    sym_tree_dispose(&n);
    CHECK(n == NULL);
}

static void test_insert_single(void)
{
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, "main", SYM_FUNC, T_UNIT);
    CHECK(root != NULL);
    CHECK(tree_count(root) == 1);
    CHECK(data_is(sym_tree_search(root, "main"), SYM_FUNC, T_UNIT));
    CHECK(sym_tree_search(root, "mai") == NULL);
    CHECK(sym_tree_search(root, "mainx") == NULL);
    sym_tree_dispose(&root);
}

static void test_insert_and_search_many(void)
{
    char *keys[] = {"m", "c", "x", "a", "e", "q", "z", "b", "d", "y"};
    type_kind_t tk[] = {T_INT, T_DOUBLE, T_STRING, T_UNIT, T_BOOL,
                        T_INT, T_DOUBLE, T_STRING, T_UNIT, T_BOOL};
    int n = (int)(sizeof keys / sizeof keys[0]);
    tnode *root;
    sym_tree_init(&root);
    for (int i = 0; i < n; i++)
        tree_ins(&root, keys[i], SYM_VAL, tk[i]);

    CHECK(tree_count(root) == n);
    CHECK(tree_valid(root));
    for (int i = 0; i < n; i++)
        CHECK(data_is(sym_tree_search(root, keys[i]), SYM_VAL, tk[i]));
    CHECK(sym_tree_search(root, "f") == NULL);
    CHECK(sym_tree_search(root, "") == NULL);
    sym_tree_dispose(&root);
}

/* poradia, ktore v obycajnom BST vytvoria zoznam - AVL ich musi vyvazit */
static void insert_sequence_and_check(int n, int mode)
{
    char buf[16];
    tnode *root;
    sym_tree_init(&root);
    for (int i = 0; i < n; i++) {
        int v;
        if (mode == 0) v = i;                          /* vzostupne */
        else if (mode == 1) v = n - 1 - i;             /* zostupne  */
        else v = (i % 2) ? n - 1 - i / 2 : i / 2;      /* cik-cak   */
        snprintf(buf, sizeof buf, "k%04d", v);
        tree_ins(&root, buf, SYM_VAR, T_INT);
    }
    CHECK(tree_count(root) == n);
    CHECK(tree_is_bst(root, NULL, NULL));
    CHECK(tree_is_avl(root));
    CHECK(tree_heights_consistent(root));
    for (int v = 0; v < n; v++) {
        snprintf(buf, sizeof buf, "k%04d", v);
        CHECK(data_is(sym_tree_search(root, buf), SYM_VAR, T_INT));
    }
    sym_tree_dispose(&root);
}

static void test_avl_ascending(void)  { insert_sequence_and_check(1000, 0); }
static void test_avl_descending(void) { insert_sequence_and_check(1000, 1); }
static void test_avl_zigzag(void)     { insert_sequence_and_check(1000, 2); }

/* vsetky 4 typy rotacii na troch uzloch */
static void test_avl_rotations(void)
{
    char *cases[4][3] = {
        {"a", "b", "c"},   /* RR */
        {"c", "b", "a"},   /* LL */
        {"a", "c", "b"},   /* RL */
        {"c", "a", "b"},   /* LR */
    };
    for (int c = 0; c < 4; c++) {
        tnode *root;
        sym_tree_init(&root);
        for (int i = 0; i < 3; i++)
            tree_ins(&root, cases[c][i], SYM_VAR, T_INT);
        CHECK(root && strcmp(root->key, "b") == 0);
        CHECK(root && root->l_ptr && strcmp(root->l_ptr->key, "a") == 0);
        CHECK(root && root->r_ptr && strcmp(root->r_ptr->key, "c") == 0);
        CHECK(tree_valid(root));
        sym_tree_dispose(&root);
    }
}

/* duplicita: strom sa nezmeni, povodne data ostanu */
static void test_duplicate(void)
{
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, "b", SYM_VAR, T_INT);
    tree_ins(&root, "a", SYM_VAR, T_DOUBLE);
    tree_ins(&root, "c", SYM_VAR, T_STRING);

    type_t *t = type_create(T_BOOL);
    tnode *r = sym_tree_insert(root, "a", mk_data(SYM_FUNC, t));
    type_free(t);
    CHECK(r != NULL);
    CHECK(tree_count(root) == 3);
    CHECK(data_is(sym_tree_search(root, "a"), SYM_VAR, T_DOUBLE));
    CHECK(tree_valid(root));
    sym_tree_dispose(&root);
}

/* typ sa pri vlozeni kopiruje: volajuci si svoj moze uvolnit */
static void test_type_is_copied(void)
{
    tnode *root;
    sym_tree_init(&root);
    type_t *t = type_create(T_STRING);
    root = sym_tree_insert(root, "s", mk_data(SYM_VAL, t));
    tdata *d = sym_tree_search(root, "s");
    CHECK(d != NULL && d->type != t);
    type_free(t);                                  /* uzol to musi prezit */
    CHECK(data_is(sym_tree_search(root, "s"), SYM_VAL, T_STRING));
    sym_tree_dispose(&root);                       /* uvolni kopiu (ASan) */
}

/* zlozeny typ (zjednotenie s triedou) sa tiez hlboko kopiruje */
static void test_union_type_is_copied(void)
{
    type_t *u = type_create(T_UNION);
    union_elem *e1 = malloc(sizeof *e1), *e2 = malloc(sizeof *e2);
    e1->union_type = type_create(T_INT);
    e2->union_type = type_create(T_CLASS);
    e2->union_type->class_name = malloc(6);
    strcpy(e2->union_type->class_name, "Point");
    e1->next = e2;
    e2->next = NULL;
    u->members = e1;

    tnode *root;
    sym_tree_init(&root);
    root = sym_tree_insert(root, "v", mk_data(SYM_VAR, u));
    type_free(u);

    tdata *d = sym_tree_search(root, "v");
    CHECK(data_is(d, SYM_VAR, T_UNION));
    CHECK(d && d->type->members && d->type->members->next);
    CHECK(d && strcmp(d->type->members->next->union_type->class_name, "Point") == 0);
    sym_tree_dispose(&root);
}

/* symbol bez typu (type == NULL) je povoleny */
static void test_null_type(void)
{
    tnode *root;
    sym_tree_init(&root);
    root = sym_tree_insert(root, "f", mk_data(SYM_FUNC, NULL));
    tdata *d = sym_tree_search(root, "f");
    CHECK(d != NULL && d->kind == SYM_FUNC);
    CHECK(d && d->type == NULL);
    sym_tree_dispose(&root);
}

static void test_min(void)
{
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, "m", SYM_VAR, T_INT);
    CHECK(sym_tree_min(root) && strcmp(sym_tree_min(root)->key, "m") == 0);
    tree_ins(&root, "t", SYM_VAR, T_INT);
    tree_ins(&root, "d", SYM_VAR, T_INT);
    tree_ins(&root, "B", SYM_VAR, T_INT);   /* 'B' < 'd' v ASCII */
    tree_ins(&root, "_x", SYM_VAR, T_INT);
    CHECK(sym_tree_min(root) && strcmp(sym_tree_min(root)->key, "B") == 0);
    sym_tree_dispose(&root);
}

/* search vracia pointer priamo do uzla -> zmena musi pretrvat */
static void test_search_returns_live_pointer(void)
{
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, "f", SYM_FUNC, T_UNIT);
    tdata *d = sym_tree_search(root, "f");
    CHECK(d != NULL);
    CHECK(d && d->state == STATE_UNKNOWN);         /* mk_data nuluje -> prvy stav */
    if (d) {
        d->state = STATE_KNOWN;
        d->explicit_ret = true;
        d->line = 42;
    }
    d = sym_tree_search(root, "f");
    CHECK(d && d->state == STATE_KNOWN && d->explicit_ret && d->line == 42);
    sym_tree_dispose(&root);
}

/* kluc sa musi kopirovat (buffer lexera sa prepisuje) */
static void test_key_is_copied(void)
{
    char buf[8] = "abc";
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, buf, SYM_VAR, T_INT);
    strcpy(buf, "zzz");
    CHECK(sym_tree_search(root, "abc") != NULL);
    CHECK(sym_tree_search(root, "zzz") == NULL);
    sym_tree_dispose(&root);
}

/* dlhe kluce - odhali chybu typu sizeof(k) namiesto strlen(k) */
static void test_long_keys(void)
{
    char a[101], b[101];
    memset(a, 'a', 100); a[100] = '\0';
    memset(b, 'a', 100); b[99] = 'b'; b[100] = '\0';
    tnode *root;
    sym_tree_init(&root);
    tree_ins(&root, a, SYM_VAR, T_INT);
    tree_ins(&root, b, SYM_VAR, T_DOUBLE);
    CHECK(tree_count(root) == 2);
    CHECK(data_is(sym_tree_search(root, a), SYM_VAR, T_INT));
    CHECK(data_is(sym_tree_search(root, b), SYM_VAR, T_DOUBLE));
    sym_tree_dispose(&root);
}

static void test_dispose(void)
{
    tnode *root;
    sym_tree_init(&root);
    sym_tree_dispose(&root);        /* prazdny strom - nesmie spadnut */
    CHECK(root == NULL);

    for (int i = 0; i < 50; i++) {
        char buf[8];
        snprintf(buf, sizeof buf, "v%d", i);
        tree_ins(&root, buf, SYM_VAR, T_INT);
    }
    sym_tree_dispose(&root);
    CHECK(root == NULL);

    tree_ins(&root, "again", SYM_VAL, T_STRING);    /* znovu pouzitelny */
    CHECK(data_is(sym_tree_search(root, "again"), SYM_VAL, T_STRING));
    sym_tree_dispose(&root);
    CHECK(root == NULL);
}

int main(void)
{
    printf("== Testy stromu ==\n");
    RUN(test_init_empty);
    RUN(test_create_node);
    RUN(test_insert_single);
    RUN(test_insert_and_search_many);
    RUN(test_avl_ascending);
    RUN(test_avl_descending);
    RUN(test_avl_zigzag);
    RUN(test_avl_rotations);
    RUN(test_duplicate);
    RUN(test_type_is_copied);
    RUN(test_union_type_is_copied);
    RUN(test_null_type);
    RUN(test_min);
    RUN(test_search_returns_live_pointer);
    RUN(test_key_is_copied);
    RUN(test_long_keys);
    RUN(test_dispose);
    return SUMMARY();
}
