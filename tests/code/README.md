# Codegen tests (`make test code`)

Small end-to-end programs: `import ifj26.*` + `@main` + one construct.
Each is compiled by `src/ifj26`, run in `ic26int` and its stdout is compared.

    <category>/NN_name.scala   program (compiler stdin)
    <category>/NN_name.in      program stdin (empty = none)
    <category>/NN_name.out     expected stdout
    <category>/NN_name.rc      optional expected interpreter exit code (default 0)

Run:

    make test code                      # everything
    make test code T=09_for             # one category
    make test code T=09_for/03_to_by    # one test
    make test code IC26INT=<path>       # interpreter (default ../ic26int-linux-x86_64)

Generated code stays in `tests/code/.build/<category>/<name>.ifjcode` (git-ignored),
run it by hand with `../ic26int-linux-x86_64 tests/code/.build/... < tests/code/....in`.

Categories go from basic to complex (fix `01_print` first, everything uses `print`):
01_print, 02_val_var, 03_assign, 04_expr, 05_bool (BOOLTHEN), 06_if, 07_if_expr (CONTROL),
08_while, 09_for (CONTROL), 10_func, 11_funexp (FUNEXP), 12_builtins, 13_scope, 14_match (ALGEBDT).

Notes:
- `print` of a Double uses C `%a` (e.g. 2.5 -> `0x1.4p+1`), `toStr` uses `%.2f`.
- `04_expr/05_div_negative`: IFJ26 `/` truncates toward zero (-7/2 = -3), IFJcode26 `IDIV` floors (-4).
- `for` supports only one generator (spec 5.3); the "two" variants are two guards.
