#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "textmode.h"
#include "pymini.h"

void pymini_run(const char* src) {
    tm_write_line("pymini_run() called!", TM_MAKE_ATTR(TM_YELLOW, TM_BLUE));
    tm_write_line(src, TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
}

// simple variable table
typedef struct {
    char name[32];
    int value;
    int used;
} Var;

#define MAX_VARS 64
static Var vars[MAX_VARS];

// forward declarations
static int eval_expr(const char* s);
static int get_var(const char* name);
static void set_var(const char* name, int value);
static void int_to_str(int val, char* out);

// tiny integer-to-string helper
static void int_to_str(int val, char* out) {
    char buf[16];
    int i = 0, neg = 0;

    if (val < 0) {
        neg = 1;
        val = -val;
    }

    do {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    } while (val > 0);

    if (neg) buf[i++] = '-';

    int j = 0;
    while (i > 0) {
        out[j++] = buf[--i];
    }
    out[j] = 0;
}

void pymini_init(void) {
    memset(vars, 0, sizeof(vars));
}

static void skip_spaces(const char** s) {
    while (**s == ' ' || **s == '\t') (*s)++;
}

static int parse_number(const char** s) {
    int val = 0;
    while (isdigit(**s)) {
        val = val * 10 + (**s - '0');
        (*s)++;
    }
    return val;
}

static int parse_factor(const char** s) {
    skip_spaces(s);

    if (isdigit(**s)) {
        return parse_number(s);
    }

    if (isalpha(**s)) {
        char name[32];
        int i = 0;
        while (isalnum(**s) && i < 31) {
            name[i++] = **s;
            (*s)++;
        }
        name[i] = 0;
        return get_var(name);
    }

    if (**s == '(') {
        (*s)++;
        int val = eval_expr(*s);
        while (**s && **s != ')') (*s)++;
        if (**s == ')') (*s)++;
        return val;
    }

    return 0;
}

static int parse_term(const char** s) {
    int val = parse_factor(s);
    skip_spaces(s);

    while (**s == '*' || **s == '/') {
        char op = **s;
        (*s)++;
        int rhs = parse_factor(s);
        if (op == '*') val *= rhs;
        else if (op == '/') val /= rhs;
        skip_spaces(s);
    }

    return val;
}

static int eval_expr(const char* s) {
    const char* p = s;
    int val = parse_term(&p);
    skip_spaces(&p);

    while (*p == '+' || *p == '-') {
        char op = *p;
        p++;
        int rhs = parse_term(&p);
        if (op == '+') val += rhs;
        else val -= rhs;
        skip_spaces(&p);
    }

    return val;
}

static int get_var(const char* name) {
    for (int i = 0; i < MAX_VARS; i++) {
        if (vars[i].used && strcmp(vars[i].name, name) == 0)
            return vars[i].value;
    }
    return 0;
}

static void set_var(const char* name, int value) {
    for (int i = 0; i < MAX_VARS; i++) {
        if (vars[i].used && strcmp(vars[i].name, name) == 0) {
            vars[i].value = value;
            return;
        }
    }
    for (int i = 0; i < MAX_VARS; i++) {
        if (!vars[i].used) {
            vars[i].used = 1;
            strcpy(vars[i].name, name);
            vars[i].value = value;
            return;
        }
    }
}

static void handle_print(const char* s) {
    const char* p = s;
    while (*p && *p != '(') p++;
    if (*p == '(') p++;

    if (*p == '"') {
        p++;
        char buf[128];
        int i = 0;
        while (*p && *p != '"' && i < 127) {
            buf[i++] = *p++;
        }
        buf[i] = 0;
        tm_write_line(buf, TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
        return;
    }

    int val = eval_expr(p);
    char out[32];
    int_to_str(val, out);
    tm_write_line(out, TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
}

void pymini_repl(void) {
    char line[128];

    tm_write_line("EditOS Python 0.1", TM_MAKE_ATTR(TM_YELLOW, TM_BLUE));

    while (1) {
        tm_write(">>> ", TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
        tm_readline(line, sizeof(line));

        if (strncmp(line, "print", 5) == 0) {
            handle_print(line);
            continue;
        }

        char* eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            char* name = line;
            char* expr = eq + 1;

            while (*name == ' ') name++;
            while (name[strlen(name)-1] == ' ') name[strlen(name)-1] = 0;

            int val = eval_expr(expr);
            set_var(name, val);
            continue;
        }

        int val = eval_expr(line);
        char out[32];
        int_to_str(val, out);
        tm_write_line(out, TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
    }
}