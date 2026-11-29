/* Integer calculator: + - * / % and brackets */
#include "tui.h"

static const char *p;
static const char *error;
static int depth;

static int32_t expression(void);

static void skip(void)
{
    while (*p == ' ')
        p++;
}

static int32_t fail(const char *why)
{
    if (!error)
        error = why;
    return 0;
}

static int32_t factor(void)
{
    skip();
    if (++depth > 40)
        return fail("too deeply nested");
    int32_t v = 0;
    if (*p == '-') {
        p++;
        v = factor();
        if (v == INT32_MIN)
            v = fail("number too large");
        else
            v = -v;
    } else if (*p == '(') {
        p++;
        v = expression();
        skip();
        if (*p == ')')
            p++;
        else
            fail("missing )");
    } else if (*p >= '0' && *p <= '9') {
        while (*p >= '0' && *p <= '9') {
            if (__builtin_mul_overflow(v, 10, &v) ||
                __builtin_add_overflow(v, *p - '0', &v))
                return fail("number too large");
            p++;
        }
    } else {
        fail("syntax error");
    }
    depth--;
    return v;
}

static int32_t term(void)
{
    int32_t v = factor();
    for (;;) {
        skip();
        char op = *p;
        if (error || (op != '*' && op != '/' && op != '%'))
            return v;
        p++;
        int32_t r = factor();
        if (error)
            return 0;
        if (op == '*') {
            if (__builtin_mul_overflow(v, r, &v))
                return fail("number too large");
        } else if (r == 0) {
            return fail("division by zero");
        } else if (v == INT32_MIN && r == -1) {
            return fail("number too large");
        } else {
            v = op == '/' ? v / r : v % r;
        }
    }
}

static int32_t expression(void)
{
    int32_t v = term();
    for (;;) {
        skip();
        char op = *p;
        if (error || (op != '+' && op != '-'))
            return v;
        p++;
        int32_t r = term();
        if (op == '+' ? __builtin_add_overflow(v, r, &v)
                      : __builtin_sub_overflow(v, r, &v))
            return fail("number too large");
    }
}

const char *calc_eval(const char *expr, int32_t *result)
{
    p = expr;
    error = NULL;
    depth = 0;
    *result = expression();
    skip();
    if (*p)
        fail("syntax error");
    return error;
}

void app_calc(void)
{
    char in[41] = "", out[48] = "";
    int n = 0;
    for (;;) {
        tui_frame("Type a sum   Enter: calculate   C: clear   Esc: back");
        tui_window(16, 7, 48, 9, "Calculator");
        tui_text(19, 9, "Whole numbers, + - * / % ( )", C_WIN);
        tui_fill(19, 11, 42, 1, ' ', C_SEL);
        tui_text(19, 11, in, C_SEL);
        tui_text(19, 13, out, C_WIN);
        tui_show(19 + n, 11);

        int k = tui_wait_key();
        if (k == KEY_ESC)
            return;
        if (k == 'c' || k == 'C') {
            n = 0;
            in[0] = out[0] = '\0';
        } else if (k == '\b' && n > 0) {
            in[--n] = '\0';
        } else if (k == '\n' && n > 0) {
            int32_t v;
            const char *err = calc_eval(in, &v);
            if (err) {
                int i = 0;
                for (; err[i]; i++)
                    out[i] = err[i];
                out[i] = '\0';
            } else {
                out[0] = '=';
                out[1] = ' ';
                tui_number(out + 2, v);
            }
        } else if (k >= 32 && k < 127 && n < 40) {
            in[n++] = k;
            in[n] = '\0';
        }
    }
}
