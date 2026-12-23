// draft.c -- writes a first C draft of the game's functions from the retail code and its debug records
//
//   draft NAME...            the drafts of these functions, on standard output
//   draft game/game_mnu.c    a whole source file
//   draft all -o DIR         every source file, under DIR
//     -skip FILE             leave out the functions listed in FILE, one per line
//     -exe FILE              the retail executable (default: the one that config/game.json names)
// HH_GAME=NAME works in games/NAME instead of the current folder.
//     -library FILE          prototypes of the library functions (default include/library.h)
//     -done DIR              leave out what the source files in DIR have already, and files with nothing left
//     -built DIR             objects of an earlier run: marks where the stack shows a test that left no code
//   draft -report DIR        the score by size, from DIR/compare.txt and the summary of the last measurement
//
// What it could not express is marked "??" in the output and counted in the summary.
// It is built for one compiler, GCC 2.96 at -O0; docs/idioms.md has the idioms.

#include <unistd.h>
#include "draft_data.h"
#include "draft_lines.h"

#include <dirent.h>
#include <sys/stat.h>

static FILE *dest;
static int out_line;              // lines written to the current file
static int last_line;             // original source line of the last thing printed

enum { WIDTH = 120 };

// Where to break a line so that at most `room` characters stay on it: outside as many parentheses as possible, there
// before && or || first, then after a comma, then before ? or :, then before + - * /.  -> 0 when there is no place
static int break_at(const char *s, int room, int *depth)
{
    int best = 0, best_depth = 99, best_kind = 9, d = *depth, at_best = d;

    for (int i = 0; s[i] && i <= room; i++) {
        int kind = 9;
        if (s[i] == '"' || s[i] == '\'') {
            char q = s[i];
            for (i++; s[i] && s[i] != q; i++) {
                i += s[i] == '\\' && s[i + 1];
            }
            continue;
        }
        if (s[i] == '/' && s[i + 1] == '*') {
            while (s[i] && !(s[i] == '*' && s[i + 1] == '/')) {
                i++;
            }
            continue;
        }
        if (s[i] == '(' || s[i] == '[' || s[i] == '{') {
            d++;
        } else if (s[i] == ')' || s[i] == ']' || s[i] == '}') {
            d--;
        }
        if (s[i] != ' ' || i < 8) {
            continue;
        }
        const char *n = s + i + 1;
        if (!strncmp(n, "&& ", 3) || !strncmp(n, "|| ", 3)) {
            kind = 1;
        } else if (s[i - 1] == ';') {
            kind = 0;
        } else if (s[i - 1] == ',') {
            kind = 2;
        } else if (!strncmp(n, "? ", 2) || !strncmp(n, ": ", 2)) {
            kind = 3;
        } else if (strchr("+-*/|&", n[0]) && n[1] == ' ') {
            kind = 4;
        } else if (s[i - 1] == '=' && s[i - 2] == ' ') {
            kind = 5;
        }
        if (kind == 9) {
            continue;
        }
        int cost = d + (kind != 5 && i < room / 4 ? 3 : 0), was = best_depth;
        if (cost < was || (cost == was && kind <= best_kind)) {
            best = i;
            best_depth = cost;
            best_kind = kind;
            at_best = d;
        }
    }
    *depth = at_best;
    return best;
}

// { a, b, c }, in a table that is too wide: the braces get lines of their own
static const char *wrapped_row(const char *line, int n)
{
    int pad = 0, level = 0;
    bool comma = n && line[n - 1] == ',';

    while (pad < n && line[pad] == ' ') {
        pad++;
    }
    int end = n - comma;
    if (n <= WIDTH || line[pad] == '"' || (line[pad] == '{' && line[end - 1] != '}') || strstr(fmt("%.*s", n, line), "// ")) {
        return fmt("%.*s", n, line);
    }
    bool braces = line[pad] == '{';
    char *in = braces ? fmt("%.*s", end - pad - 4, line + pad + 2) : fmt("%.*s", n - pad, line + pad), *r = "";
    int left = pad + (braces ? 4 : 0);
    while ((int) strlen(in) > WIDTH - left) {
        int at = break_at(in, WIDTH - left, &level);
        if (!at) {
            break;
        }
        r = fmt("%s%*s%.*s\n", r, left, "", at, in);
        in += at + 1;
    }
    r = fmt("%s%*s%s", r, left, "", in);
    return braces ? fmt("%*s{\n%s\n%*s}%s", pad, "", r, pad, "", comma ? "," : "") : r;
}

static const char *wrapped(const char *text, int depth)
{
    size_t n = strlen(text);
    int room = WIDTH - depth * 4, level = 0;
    char *r = "";
    const char *note = strstr(text, ": the debug info lists it and the stack frame has room for it");

    if (strchr(text, '\n') && !depth && strstr(text, " = {\n")) {
        for (const char *p = text, *e; *p; p = *e ? e + 1 : e) {
            e = p + strcspn(p, "\n");
            r = fmt("%s%s%s", r, wrapped_row(p, e - p), *e ? "\n" : "");
        }
        return r;
    }
    if ((int) n <= room || strchr(text, '\n') || text[0] == '#') {
        return text;
    }
    if (note) {
        return fmt("%.*s: the debug info and the stack frame have it", (int) (note - text), text);
    }
    if (strstr(text, "// ")) {
        return text;
    }
    while ((int) strlen(text) > room) {
        int at = break_at(text, room, &level);
        if (!at) {
            break;
        }
        r = fmt("%s%.*s\n%*s", r, at, text, depth * 4 + 8, "");
        text += at + 1;
        room = WIDTH - depth * 4 - 8;
    }
    return fmt("%s%s", r, text);
}

static void put(int depth, const char *text)
{
    text = wrapped(text, depth);
    fprintf(dest, "%*s%s\n", text[0] ? depth * 4 : 0, "", text);
    for (; *text; text++) {
        out_line += *text == '\n';
    }
    out_line++;
}

static const char *once_macro(St *body);

static const char *label_name(u32 addr)
{
    for (int i = 0; i < n_labels; i++) {
        if (labels[i] == addr) {
            return fmt("label%d", i + 1);
        }
    }
    return "label";
}

static void print_chain(St *s, int depth, bool first, int scope);
static int switch_scope(const St *s, int scope);
static int statement_scope(const St *s, int scope);
static void print_variables(int scope, int depth);
static int scope_now;             // the lexical block being printed
static bool after_label;          // a declaration can't follow a case label

static const char *simple_text(St *s)
{
    switch (s->kind) {
    case S_STORE:
        plain_step = old_compiler && !s->stepped && holds_load(s->to);
        const char *t = assign_text(s->to, s->size, s->flt, s->e, false).s;
        plain_step = false;
        return t;
    case S_COPY: return copy_text(s).s;
    case S_CALL: return call_text(s->e).s;
    }
    return NULL;
}

static bool leaves(const St *s)                            // does this list of statements end in a jump?
{
    if (!s) {
        return false;
    }
    while (s->next) {
        s = s->next;
    }
    return s->kind == S_BREAK || s->kind == S_CONTINUE || s->kind == S_RETURN || s->kind == S_GOTO;
}

// "} else if (x) {" is one line, noted at the jump over it.  A test with a line of its own stood in braces: "} else {", "if (x) {"
static bool own_line(const St *s)
{
    return (!s->text || s->body) && !s->chained && note_at(fn->file, s->addr) >= 0;
}

static const char nothing_under[] = "// nothing under this test in the release";      // the words that the rule checker looks for

static void print_if(St *s, int depth, const char *lead)
{
    Node *c = s->e;
    St *yes = s->body, *no = s->other;

    if (!yes && !no && old_compiler && !(s->text && eq(s->text, "test"))) {
        // 2.9 leaves the branches: one for if (x) { }, a jump around a jump when it ends in an || or has an empty else too
        const Node *last = c;
        while (last->op == N_LAND) {
            last = last->b;
        }
        put(depth, fmt("%sif (%s) {", lead, condition(c).s));
        put(depth + 1, nothing_under);
        if (s->text && last->op != N_LOR) {
            put(depth, "} else {");
            put(depth + 1, nothing_under);
        }
        problem("a test with nothing under it");
        put(depth, "}");
        last_line = s->line;
        return;
    }
    if (!yes && s->text && (no || eq(s->text, "test"))) {  // the code jumps around a jump: this branch was there
        put(depth, fmt("%sif (%s) {", lead, condition(c).s));
        put(depth + 1, nothing_under);
        problem("an empty branch");
        if (!no) {
            last_line = s->line;
            put(depth, "}");
            return;
        }
        last_line += 2;
    } else if (!yes && no) {
        c = negate(c);
        yes = no;
        no = NULL;
    }
    if (yes || !s->text) {
        put(depth, fmt("%sif (%s) {", lead, condition(c).s));
        if (!yes && !no) {                                 // the test alone would have left no branch
            put(depth + 1, "// ?? nothing is left of this branch, nor of the \"else if\" that must have followed");
            problem("a test with nothing under it");
        }
        print_chain(yes, depth + 1, true, scope_now);
        last_line++;
    }
    if (no) {
        if (no->kind == S_LOADED && !no->next && !(no->e->op >= N_FEQ && no->e->op <= N_FGE) && no->e->op != N_LNOT) {
            put(depth, fmt("} else if (%s) {", condition(no->e).s));
            put(depth + 1, nothing_under);
            put(depth, "} else {");
            put(depth + 1, nothing_under);
            put(depth, "}");
            problem("a test with nothing under it");
            return;
        }
        if (no->kind == S_IF && !no->next && !statement_scope(no, scope_now) && !own_line(no)) {
            print_if(no, depth, "} else ");
            return;
        }
        put(depth, "} else {");
        print_chain(no, depth + 1, true, scope_now);
        last_line++;
    } else if (yes && s->empty_else) {
        put(depth, "} else {");
        put(depth + 1, nothing_under);
    }
    put(depth, "}");
}

static void print_switch(St *s, int depth)
{
    CE e = rv(s->e, NULL);
    int outer = scope_now;

    if (is_ptr(e.t) && s->body && !s->body->next && s->body->nlabels == 1 && !s->body->labels[0].value) {
        put(depth, fmt("if (%s) {", e.s));                 // no pointer is switched on: the first branch must be empty
        put(depth + 1, nothing_under);
        problem("a test with nothing under it");
        put(depth, "} else {");
        print_chain(s->body->body, depth + 1, true, scope_now);
        put(depth, "}");
        last_line++;
        return;
    }
    put(depth, fmt("switch (%s) {", e.s));
    for (int inner; (inner = switch_scope(s, scope_now)) != 0;) {          // variables that several cases share
        fn->b[inner].open = true;
        print_variables(inner, depth + 1);
        put(0, "");
        scope_now = inner;
    }
    bool text = false;                                     // a switch over characters
    for (St *c = s->body; c; c = c->next) {
        for (int i = 0; i < c->nlabels; i++) {
            text |= number(c->labels[i].value, e.t).s[0] == '\'';
        }
    }
    for (St *c = s->body; c; c = c->next) {
        if (c->is_default && !c->nlabels) {
            put(depth, "default:");
        } else {
            for (int i = 0; i < c->nlabels; i++) {
                put(depth, fmt("case %s:", text && !c->labels[i].value ? "'\\0'" : number(c->labels[i].value, e.t).s));
            }
            if (c->is_default) {
                put(depth, "default:");
            }
        }
        last_line = c->body && c->body->line ? c->body->line : last_line;
        after_label = true;
        print_chain(c->body, depth + 1, true, scope_now);
        after_label = false;
        if (!leaves(c->body)) {
            if (c->next || !c->body || !old_compiler) {    // 2.9 has a jump for the last break; too
                put(depth + 1, c->next ? "// fall through" : "break;");
            }
        }
        last_line++;
    }
    put(depth, "}");
    last_line++;
    scope_now = outer;
}

static void print_statement(St *s, int depth)
{
    const char *t;

    switch (s->kind) {
    case S_STORE: case S_COPY: case S_CALL:
        put(depth, fmt("%s;", simple_text(s)));
        break;
    case S_LOADED: {                                       // a value nobody uses
        CE v;
        Node *n = s->e;
        if (!is_compare(n)) {
            put(depth, fmt("if (%s) {", condition(n).s));
            put(depth + 1, nothing_under);
            put(depth, "} else {");
            put(depth + 1, nothing_under);
            put(depth, "}");
            problem("a test with nothing under it");
        } else {
            v = condition(n);
            char *c = fmt("%s", v.s);
            for (char *p = c; *p; p++) {                   // comments don't nest
                if ((p[0] == '/' && p[1] == '*') || (p[0] == '*' && p[1] == '/')) {
                    p[0] = p[1] = ' ';
                }
            }
            put(depth, fmt("// ?? computed and not used: %s", c));
            problem("a value nobody uses");
        }
        break;
    }
    case S_EXPR:
        put(depth, s->text[0] == '/' ? s->text : fmt("%s;", s->text));
        break;
    case S_IF:
        print_if(s, depth, "");
        break;
    case S_WHILE:
        put(depth, fmt("while (%s) {", s->e ? condition(s->e).s : "1"));
        print_chain(s->body, depth + 1, true, scope_now);
        put(depth, "}");
        last_line++;
        break;
    case S_FOR: {
        char *step = "", *init = "";
        for (St *q = s->step; q; q = q->next) {
            t = simple_text(q);
            if (!t) {
                problem("a statement in the step of a for loop");
                t = "0 /* ?? */";
            }
            step = fmt("%s%s%s", step, step[0] ? ", " : "", t);
        }
        for (St *q = s->init; q; q = q->next) {
            init = fmt("%s%s%s", init, init[0] ? ", " : "", simple_text(q));
        }
        in_loop_test = true;
        const char *test = s->e ? condition(s->e).s : "";
        in_loop_test = false;
        put(depth, fmt("for (%s;%s%s;%s%s) {", init, s->e ? " " : "", test, step[0] ? " " : "", step));
        print_chain(s->body, depth + 1, true, scope_now);
        put(depth, "}");
        last_line++;
        break;
    }
    case S_DO:
        if (!s->e && (t = once_macro(s->body))) {
            put(depth, fmt("%s;", t));
            break;
        }
        put(depth, "do {");
        print_chain(s->body, depth + 1, true, scope_now);
        put(depth, fmt("} while (%s);", s->e ? condition(s->e).s : "0"));
        last_line++;
        break;
    case S_SWITCH:
        print_switch(s, depth);
        break;
    case S_BREAK:
        put(depth, "break;");
        break;
    case S_CONTINUE:
        put(depth, "continue;");
        break;
    case S_RETURN:
        if (s->e && is_struct(fn->ret) && size_of(fn->ret) > 8) {
            put(depth, fmt("return %s;", struct_value(s->e, s->size, fn->ret).s));
            break;
        }
        put(depth, s->e ? fmt("return %s;", convert(rv(s->e, fn->ret), fn->ret).s) : "return;");
        break;
    case S_GOTO:
        problem("a goto");
        put(depth, fmt("goto %s;    // ??", label_name(s->label)));
        break;
    case S_LABEL:
        put(depth > 0 ? depth - 1 : 0, fmt("%s:", label_name(s->label)));
        break;
    }
}

// Three assignments on one line, to x, y and z, came from a macro.  RenderWare's own are known by name; for the one that
// sets three constants library.h has a name of ours.
static bool like(const char *a, const char *b, char member)
{
    for (; *a && *b; a++, b++) {
        if (*a == *b) {
            continue;
        }
        if (*a != 'x' || *b != member || isalnum((u8) a[1]) || a[1] == '_' || (a[-1] != '.' && a[-1] != '>')) {
            return false;
        }
    }
    return !*a && !*b;
}

// "&p->pos" for "(&p->pos)->x", "&v" for "v.x"; NULL when s isn't the member of anything
static const char *object_of(const char *s, size_t n)
{
    int depth = 0;

    for (size_t i = 0; i < n; i++) {
        depth += (s[i] == '(' || s[i] == '[') - (s[i] == ')' || s[i] == ']');
        if (s[i] == ' ' && !depth) {
            return NULL;
        }
    }
    if (n > 3 && !strncmp(s + n - 3, "->x", 3)) {
        n -= 3;
        return s[0] == '(' && s[n - 1] == ')' ? dupn(s + 1, n - 2) : dupn(s, n);
    }
    if (n > 2 && !strncmp(s + n - 2, ".x", 2)) {
        return fmt("&%s", plain(dupn(s, n - 2)));
    }
    return NULL;
}

static const char *vector_macro(St *s)
{
    St *q = s->next, *u = q ? q->next : NULL;
    const char *t[3], *eq1, *to, *e, *op = NULL, *a, *b;
    int p = problems, depth = 0;

    if (s->kind != S_STORE || !q || !u || q->kind != S_STORE || u->kind != S_STORE || s->line != q->line || s->line != u->line || !s->line) {
        return NULL;
    }
    if (s->to->a == NULL && s->to->op != N_FRAME) {
        return NULL;
    }
    t[0] = simple_text(s);
    t[1] = simple_text(q);
    t[2] = simple_text(u);
    if (problems != p) {
        problems = p;
        return NULL;
    }
    eq1 = strstr(t[0], " = ");
    e = strstr(t[0], "= ");
    if (!e) {
        return NULL;
    }
    to = object_of(t[0], (eq1 ? eq1 : e - 2) - t[0]);
    if (!to) {
        return NULL;
    }
    if (like(t[0], t[1], 'y') && like(t[0], t[2], 'z')) {
        char sign = eq1 ? 0 : e[-1];
        e += 2;
        for (const char *c = e; *c; c++) {
            depth += (*c == '(' || *c == '[') - (*c == ')' || *c == ']');
            if (*c == ' ' && !depth && c[2] == ' ' && !op) {
                op = c + 1;
            }
        }
        if (sign) {                                        // v.x -= w.x
            b = object_of(e, strlen(e));
            if (b && (sign == '-' || sign == '+')) {
                return fmt("%s(%s, %s, %s)", sign == '-' ? "RwV3dSub" : "RwV3dAdd", to, to, b);
            }
            return sign == '*' && !b ? fmt("RwV3dScale(%s, %s, %s)", to, to, e) : NULL;
        }
        if (!op) {
            return eq1 ? fmt("SET_VECTOR(%s, %s, %s, %s)", to, e, strstr(t[1], " = ") + 3, strstr(t[2], " = ") + 3) : NULL;
        }
        a = object_of(e, op - 1 - e);
        b = object_of(op + 2, strlen(op + 2));
        if (a && b && (*op == '-' || *op == '+')) {
            return fmt("%s(%s, %s, %s)", *op == '-' ? "RwV3dSub" : "RwV3dAdd", to, a, b);
        }
        if (a && !b && *op == '*') {
            const char *k = op + 2;
            int d = 0;
            bool one = true;                               // a single factor
            for (const char *c = k; *c; c++) {
                d += (*c == '(' || *c == '[') - (*c == ')' || *c == ']');
                one &= d || *c != ' ';
            }
            if (one) {
                return fmt("RwV3dScale(%s, %s, %s)", to, a, k[0] == '(' && k[strlen(k) - 1] == ')' ? dupn(k + 1, strlen(k) - 2) : k);
            }
        }
        return NULL;
    }
    if (eq1) {                                             // three values
        const char *v[3];
        int n = eq1 - t[0];
        for (int i = 0; i < 3; i++) {
            const char *x = strstr(t[i], " = ");
            if (!x || x - t[i] != n || !like(dupn(t[0], n), dupn(t[i], n), "xyz"[i]) || strstr(x + 3, " = ")) {
                return NULL;
            }
            v[i] = x + 3;
        }
        return fmt("SET_VECTOR(%s, %s, %s, %s)", to, v[0], v[1], v[2]);
    }
    return NULL;
}

// The same for the four parts of a colour
static const char *color_macro(St *s)
{
    static const char *const part[] = { "red = ", "green = ", "blue = ", "alpha = " };
    const char *v[4], *to = NULL;
    int p = problems, f = folded;
    St *q = s;

    for (int i = 0; i < 4; i++, q = q->next) {
        if (!q || q->kind != S_STORE || q->line != s->line || !s->line) {
            return NULL;
        }
        const char *t = simple_text(q), *at = strstr(t, part[i]);
        folded = f;
        if (problems != p) {
            problems = p;
            return NULL;
        }
        if (!at || at < t + 3 || strstr(at + strlen(part[i]), " = ")) {
            return NULL;
        }
        v[i] = at + strlen(part[i]);
        const char *head = dupn(t, at - t);
        if (to && !eq(to, head)) {
            return NULL;
        }
        to = head;
    }
    size_t n = strlen(to);
    const char *name = "SET_COLOR";
    if (n > 15 && !strcmp(to + n - 15, ")->u.els.color.") && !strncmp(to, "(&", 2)) {            // RenderWare's
        name = "RwIm2DVertexSetIntRGBA";
        to = dupn(to + 1, n - 16);
    } else if (n > 13 && !strcmp(to + n - 13, ".u.els.color.")) {
        name = "RwIm2DVertexSetIntRGBA";
        to = fmt("&%s", dupn(to, n - 13));
    } else if (n > 3 && !strcmp(to + n - 3, ")->") && !strncmp(to, "(&", 2)) {
        to = dupn(to + 1, n - 4);
    } else {
        return NULL;
    }
    return fmt("%s(%s, %s, %s, %s, %s)", name, to, v[0], v[1], v[2], v[3]);
}

// RenderWare's macros that are a do { } while (0): this is the body of one
static const char *once_macro(St *body)
{
    static const char *const unit[] = {
        "->right.x = %s->up.y = %s->at.z = 1.0f", "->right.y = %s->right.z = %s->up.x = 0.0f", "->up.z = %s->at.x = %s->at.y = 0.0f",
        "->pos.x = %s->pos.y = %s->pos.z = 0.0f", "->flags |= 0x20003" };
    int count = folded, p = problems, n = 0;
    const char *m = body ? vector_macro(body) : NULL, *t;

    if (m && !body->next->next->next && !strncmp(m, "RwV3d", 5)) {
        const char *open = strchr(m, '(');
        return fmt("%.*sMacro%s", (int) (open - m), m, open);
    }
    folded = count;
    m = body && !m ? color_macro(body) : NULL;
    if (m && !body->next->next->next->next && !strncmp(m, "RwIm2D", 6)) {
        return m;
    }
    folded = count;
    t = body ? simple_text(body) : NULL;
    if (t && !body->next && (m = strstr(t, "->object.flags = "))) {
        return fmt("RpGeometrySetFlags(%.*s, %s)", (int) (m - t), t, m + 17);
    }
    const char *to = t && (m = strstr(t, "->right.x = ")) ? dupn(t, m - t) : NULL;
    for (St *q = body; to && q; q = q->next, n++) {
        const char *x = n < 5 ? simple_text(q) : NULL;
        if (!x || !eq(x, fmt("%s%s", to, fmt(unit[n], to, to)))) {
            to = NULL;
        }
    }
    problems = p;
    folded = count;
    return to && n == 5 ? fmt("RwMatrixSetIdentity(%s)", to) : NULL;
}

static bool in_scope(const St *s, int i)
{
    return s->addr >= fn->b[i].lo && s->addr < fn->b[i].hi;
}

static bool any_in_scope(const St *s, int i)               // of a list, or below it
{
    for (; s; s = s->next) {
        if ((in_scope(s, i) && s->kind != S_CASE) || any_in_scope(s->init, i) || any_in_scope(s->body, i) || any_in_scope(s->other, i) || any_in_scope(s->step, i)) {
            return true;
        }
    }
    return false;
}

static int cases_in_scope(const St *s, int i)
{
    int n = 0;

    for (const St *c = s->body; c; c = c->next) {
        n += any_in_scope(c->body, i);
    }
    return n;
}

static bool is_child(int i, int scope)                     // a block with variables just inside this one, not printed yet
{
    bool any = false;
    int up = fn->b[i].parent;

    for (int k = 0; k < fn->nl && !any; k++) {
        any = fn->l[k].block == i && !fn->l[k].hidden;
    }
    for (int k = 0; k < fn->ns && !any; k++) {
        any = fn->s[k]->block == i;
    }
    while (up && up != scope) {
        up = fn->b[up].parent;
    }
    return any && up == scope && !fn->b[i].open && !fn->b[i].lost;
}

// The block that has to be opened before this statement, because the statement or two parts of it are inside; or 0
static int statement_scope(const St *s, int scope)
{
    for (int i = 1; i < fn->nb; i++) {
        if (!is_child(i, scope)) {
            continue;
        }
        if (in_scope(s, i)) {
            return i;
        }
        if (s->kind == S_SWITCH ? false : any_in_scope(s->body, i) + any_in_scope(s->other, i) + (any_in_scope(s->init, i) || any_in_scope(s->step, i)) > 1) {
            return i;
        }
    }
    return 0;
}

static int switch_scope(const St *s, int scope)
{
    for (int i = 1; i < fn->nb; i++) {
        if (is_child(i, scope) && cases_in_scope(s, i) > 1) {
            return i;
        }
    }
    return 0;
}

// int a[] = { 1, 2 }; -- 2.9 works out the address twice when the value gives the array its size
static bool sized_by_value(const Local *l)
{
    int off = l->slot + fn_frame, seen = 0;

    for (u32 a = fn->addr; old_compiler && l->init && is_array(l->type) && a < fn->addr + fn->size; a += 4) {
        u32 w = insn(a);
        bool address = off ? OP(w) == 9 && RS(w) == 30 && IMM(w) == off : OP(w) == 0 && FN(w) == 45 && RS(w) == 30 && RT(w) == 0 && RD(w) != 29;
        seen = address ? seen + 1 : 0;
        if (seen == 2) {
            return true;
        }
    }
    return false;
}

static void print_variables(int scope, int depth)
{
    int unused = 0;

    for (int order = 0; order < fn->n_order; order++) {
        for (int i = 0; i < fn->ns; i++) {
            if (fn->s[i]->block == scope && fn->s[i]->order == order) {
                put(depth, variable_text(fn->s[i], depth));
            }
        }
        for (int i = 0; i < fn->nl; i++) {
            Local *l = &fn->l[i];
            if (l->block != scope || l->order != order || l->hidden) {
                continue;
            }
            const char *name = declare(l->type, l->name), *size = sized_by_value(l) ? strstr(name, fmt("%s[", l->name)) : NULL;
            if (size) {
                size += strlen(l->name) + 1;
                name = fmt("%.*s%s", (int) (size - name), name, strchr(size, ']'));
            }
            char *d = fmt("%s%s%s%s;", l->reg >= 0 ? "register " : "", name, l->init ? " = " : "", l->init ? l->init : "");
            if (!l->used && !l->touched) {
                d = fmt("%s    // %s", d, l->reg >= 0 ? "unused in the original as well: the debug info lists it" : unused++ ? "unused as well" : "unused in the original as well: the debug info lists it and the stack frame has room for it");
            }
            put(depth, d);
        }
    }
}

static bool only_leaves(const St *s)
{
    return s->kind == S_BREAK || s->kind == S_CONTINUE || s->kind == S_GOTO || s->kind == S_LABEL || (s->kind == S_RETURN && !s->e);
}

static void print_chain(St *s, int depth, bool first, int scope)
{
    int outer = scope_now;
    bool labelled = after_label;

    scope_now = scope;
    for (; s; s = s->next) {
        int inner = statement_scope(s, scope);
        after_label = labelled;
        labelled = false;
        if (inner) {
            bool all = first && !after_label;
            St *q = s, *end = s;
            for (; q; q = q->next) {                       // up to the last statement with a part inside
                St *rest = q->next;
                q->next = NULL;
                if (any_in_scope(q, inner)) {
                    end = q;
                }
                q->next = rest;
            }
            q = end->next;
            for (St *k = q; k; k = k->next) {
                all &= only_leaves(k);
            }
            fn->b[inner].open = true;
            after_label = false;
            if (all) {                                     // the whole body is the block
                print_variables(inner, depth);
                put(0, "");
                scope = scope_now = inner;
            } else {
                end->next = NULL;
                put(depth, "{");
                print_variables(inner, depth + 1);
                put(0, "");
                print_chain(s, depth + 1, true, inner);
                put(depth, "}");
                last_line++;
                end->next = q;
                s = end;
                first = false;
                continue;
            }
        }
        if (s->kind == S_LABEL && !s->next) {
            put(depth - 1, fmt("%s:", label_name(s->label)));
            put(depth, ";");
            continue;
        }
        if (!first && s->line > last_line + 1 && last_line) {
            put(0, "");                                    // the original had a blank line or a comment here
        }
        if (s->line) {
            last_line = s->line;
        }
        after_label = false;
        int count = folded;
        const char *macro = vector_macro(s), *color = macro ? NULL : color_macro(s);
        if (macro || color) {
            put(depth, fmt("%s;", macro ? macro : color));
            s = color ? s->next->next->next : s->next->next;
            first = false;
            continue;
        }
        folded = count;
        print_statement(s, depth);
        first = false;
    }
    scope_now = outer;
}

// ---------------------------------------------------------------- one function

static char *prototype(Func *f)
{
    char *s = "";

    for (int i = 0; i < f->np; i++) {
        s = fmt("%s%s%s%s", s, i ? ", " : "", f->p[i].reg >= 0 && !f->is_inline ? "register " : "", declare(f->p[i].type, f->p[i].name));
    }
    if (f->varargs) {
        s = fmt("%s, ...", s);
    }
    return fmt("%s%s%s(%s)", f->is_static ? "static " : "", f->is_inline ? "inline " : "", declare(f->ret, f->name), s[0] ? s : "void");
}

// Which of the variables recorded before the first inner block belong to it?  The ones after the last that is used outside.
static void place_variables(Func *f)
{
    int last = -1;
    u32 high[32] = { 0 };

    for (int i = 0; i < f->nl; i++) {
        f->l[i].used = false;
        f->l[i].lo = f->b[f->l[i].block].lo;
        f->l[i].hi = f->b[f->l[i].block].hi;
    }
    for (int i = 0; i < f->nb; i++) {
        f->b[i].open = false;
    }
    if (f->nb < 2) {
        return;
    }
    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a), to = 0;
        int op = OP(w);
        bool inside = a >= f->b[1].lo && a < f->b[1].hi;
        if (op == 15) {
            high[RT(w)] = w << 16;
        }
        if (op < 8 || op == 15 || inside) {
            continue;
        }
        if (RS(w) == 30) {
            Local *l = slot_owner(IMM(w), a);
            if (l >= f->l && l < f->l + f->nl && l->order < f->split && l->order > last) {
                last = l->order;
            }
            continue;
        }
        to = RS(w) == 28 ? gp_value + IMM(w) : high[RS(w)] ? high[RS(w)] + IMM(w) : 0;
        for (int i = 0; to && i < f->ns; i++) {
            if (to >= f->s[i]->addr && to < f->s[i]->addr + f->s[i]->size && f->s[i]->order < f->split && f->s[i]->order > last) {
                last = f->s[i]->order;
            }
        }
    }
    for (int i = 0; i < f->nl; i++) {
        if (f->l[i].block == 1 && f->l[i].order < f->split && f->l[i].order <= last) {
            f->l[i].block = 0;
            f->l[i].lo = f->addr;
            f->l[i].hi = 0xFFFFFFFF;
        }
    }
    for (int i = 0; i < f->ns; i++) {
        if (f->s[i]->block == 1 && f->s[i]->order < f->split && f->s[i]->order <= last) {
            f->s[i]->block = 0;
        }
    }
}

typedef struct {
    int any;                                               // instructions that use its variables
    u32 lo, hi;
} Group;

static void statement_range(Func *f, u32 *lo, u32 *hi)
{
    while (*lo > f->addr && note_at(f->file, *lo) < 0) {
        *lo -= 4;
    }
    while (*hi < f->addr + f->size && note_at(f->file, *hi) < 0) {
        *hi += 4;
    }
}

static int add_block(Func *f, u32 lo, u32 hi)
{
    statement_range(f, &lo, &hi);
    GROW(f->b, f->nb, f->cb);
    f->b[f->nb] = (Scope) { lo, hi, -1, false, false };
    return f->nb++;
}

static bool covers(const Local *l, int off);

// Variables of the function's own block can't have their stack space behind that of an inner block: they are in another
// inner block, after it.  When the first inner block uses them as well, there is only one block.
static void place_the_rest(Func *f)
{
    int most = -1, any = 0;
    u32 lo = 0, hi = 0;
    bool inside = false;

    for (int i = 0; i < f->nl; i++) {
        if (f->l[i].block == 1 && f->l[i].order < f->split && f->l[i].reg < 0 && !f->l[i].hidden && f->l[i].order > most) {
            most = f->l[i].order;
        }
    }
    for (u32 a = f->addr; most >= 0 && a < f->addr + f->size; a += 4) {
        u32 w = insn(a);
        if (RS(w) != 30 || OP(w) < 8 || OP(w) == 15) {
            continue;
        }
        for (int i = 0; i < f->nl; i++) {
            Local *l = &f->l[i];
            if (l->block == 0 && l->order > most && covers(l, IMM(w))) {
                lo = lo ? lo : a;
                hi = a + 4;
                inside |= a >= f->b[1].lo && a < f->b[1].hi;
                any++;
            }
        }
    }
    if (!any) {
        return;
    }
    int nb = inside ? 0 : add_block(f, lo, hi);
    for (int i = 0; i < f->nl; i++) {
        Local *l = &f->l[i];
        if (inside ? l->block == 1 && l->order < f->split : l->block == 0 && l->order > most && l->reg < 0 && !l->hidden) {
            l->block = nb;
            l->lo = nb ? f->b[nb].lo : f->addr;
            l->hi = nb ? f->b[nb].hi : 0xFFFFFFFF;
        }
    }
}

static bool covers(const Local *l, int off)
{
    int n = size_of(l->type);

    return l->reg < 0 && !l->hidden && off >= l->slot + fn_frame && off < l->slot + fn_frame + (n ? n : 4);
}

typedef struct {
    u32 pc;
    int off;
    bool store, first;                                     // a statement starts between the one before and this one
} Access;

// Which group of variables does each access belong to?  The groups follow each other in the records as in the code, and a
// variable is written before it is read.  Cut the accesses into as many runs as there are groups, at the widest gaps.
static void share_out(Func *f, const int *v, const int *group, int n, Group *g, int ng)
{
    Access *acc = NULL;
    int na = 0, ca = 0;

    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a);
        if (RS(w) != 30 || OP(w) < 8 || OP(w) == 15) {
            continue;
        }
        for (int k = 0; k < n; k++) {
            if (group[k] && covers(&f->l[v[k]], IMM(w))) {
                bool first = !na;
                for (u32 q = a; na && q > acc[na - 1].pc; q -= 4) {
                    first |= note_at(f->file, q) >= 0;
                }
                GROW(acc, na, ca);
                acc[na++] = (Access) { a, IMM(w), OP(w) >= 40 || OP(w) == 9 || OP(w) == 31, first };
                break;
            }
        }
    }
    double *best = calloc((ng + 1) * (na + 1), sizeof(double));
    int *from = calloc((ng + 1) * (na + 1), sizeof(int));
    for (int i = 1; i <= na; i++) {
        best[i] = -1e9;
    }
    for (int k = 1; k <= ng; k++) {
        for (int i = 0; i <= na; i++) {
            double cost = 0;
            best[k * (na + 1) + i] = best[(k - 1) * (na + 1) + i] - 10;      // a group that no code uses
            from[k * (na + 1) + i] = i;
            for (int j = i - 1; j >= 0; j--) {             // the group has the accesses j to i - 1
                bool mine = false;
                for (int q = 0; q < n && !mine; q++) {
                    mine = group[q] == k && covers(&f->l[v[q]], acc[j].off);
                }
                if (!mine) {
                    break;
                }
                cost = 0;
                for (int q = j; q < i; q++) {              // variables read before they are written
                    bool known = acc[q].store;
                    for (int e = j; e < q && !known; e++) {
                        known = acc[e].off == acc[q].off;
                    }
                    cost += known ? 0 : 5;
                }
                double gap = j ? (acc[j].pc - acc[j - 1].pc) / 1e5 : 0;
                double now = best[(k - 1) * (na + 1) + j] - cost + gap;
                if (acc[j].first && now > best[k * (na + 1) + i]) {
                    best[k * (na + 1) + i] = now;
                    from[k * (na + 1) + i] = j;
                }
            }
        }
    }
    for (int k = ng, i = na; k > 0; k--) {
        int j = from[k * (na + 1) + i];
        if (j < i) {
            g[k].any = i - j;
            g[k].lo = acc[j].pc;
            g[k].hi = acc[i - 1].pc + 4;
            statement_range(f, &g[k].lo, &g[k].hi);
        }
        i = j;
    }
    free(best);
    free(from);
}

// Variables that share stack space were in different blocks, one after the other.  Not every block has a record.
static void split_by_slots(Func *f)
{
    int blocks = f->nb;

    for (int b = 0; b < blocks; b++) {
        int v[256], group[256], n = 0, ng = 0, start = -1;
        Group g[64] = { { 0 } };

        for (int i = 0; i < f->nl && n < 256; i++) {
            if (f->l[i].block == b && f->l[i].reg < 0 && !f->l[i].hidden) {
                group[n] = 0;
                v[n++] = i;
            }
        }
        for (int k = 0; k < n && ng < 62; k++) {
            int least = n;
            bool here = false;
            for (int a = start < 0 ? 0 : start; a < k; a++) {
                for (int w = k; w < n && !group[a]; w++) {
                    if (covers(&f->l[v[a]], f->l[v[w]].slot + fn_frame) || covers(&f->l[v[w]], f->l[v[a]].slot + fn_frame)) {
                        least = a < least ? a : least;
                        here |= w == k;
                    }
                }
            }
            if (here) {
                ng++;
                for (int a = start < 0 ? least : start; a < k; a++) {
                    group[a] = ng;
                }
                start = k;
            }
        }
        if (start < 0) {
            continue;
        }
        ng++;
        int tail = n;                                      // the ones after the last that shares its space can be of a later block
        for (int a = n - 1; a > start; a--) {
            bool shares = false;
            for (int w = 0; w < n && !shares; w++) {
                shares = w != a && (covers(&f->l[v[a]], f->l[v[w]].slot + fn_frame) || covers(&f->l[v[w]], f->l[v[a]].slot + fn_frame));
            }
            if (shares) {
                break;
            }
            tail = a;
        }
        for (int a = start; a < tail; a++) {
            group[a] = ng;
        }
        share_out(f, v, group, n, g, ng);
        if (tail < n) {
            Group *own = &g[ng + 1];
            for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
                u32 w = insn(a);
                for (int k = tail; k < n && RS(w) == 30 && OP(w) >= 8 && OP(w) != 15; k++) {
                    if (covers(&f->l[v[k]], IMM(w))) {
                        own->lo = own->any++ ? own->lo : a;
                        own->hi = a + 4;
                    }
                }
            }
            if (own->any) {
                statement_range(f, &own->lo, &own->hi);
            }
            bool inside = !own->any || (g[ng].any && own->lo >= g[ng].lo && own->hi <= g[ng].hi);
            for (int a = tail; a < n; a++) {
                group[a] = inside ? ng : ng + 1;
            }
            ng += !inside;
        }
        for (int k = 1; k <= ng; k++) {
            int nb = add_block(f, g[k].any ? g[k].lo : 0, g[k].any ? g[k].hi : 0);
            f->b[nb].lost = !g[k].any;
            for (int i = 0; i < n; i++) {
                if (group[i] == k) {
                    Local *l = &f->l[v[i]];
                    l->block = nb;
                    l->lo = f->b[nb].lo;
                    l->hi = f->b[nb].hi;
                }
            }
        }
    }
}

// In a function with a switch the record of a block can lie around other code than its variables are used in
static void move_blocks(Func *f)
{
    for (int b = 1; b < f->nb; b++) {
        u32 lo = 0, hi = 0;
        bool inside = false;
        for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
            u32 w = insn(a);
            if (RS(w) != 30 || OP(w) < 8 || OP(w) == 15) {
                continue;
            }
            Local *l = slot_owner(IMM(w), a);
            if (l && l >= f->l && l < f->l + f->nl && l->block == b) {
                inside |= a >= f->b[b].lo && a < f->b[b].hi;
                lo = lo ? lo : a;
                hi = a + 4;
            }
        }
        if (!inside && lo) {
            statement_range(f, &lo, &hi);
            f->b[b].lo = lo;
            f->b[b].hi = hi;
            for (int i = 0; i < f->nl; i++) {
                if (f->l[i].block == b) {
                    f->l[i].lo = lo;
                    f->l[i].hi = hi;
                }
            }
        }
    }
}

// Two variables of one name can't be declared in one block, but the debug info has them there when the inner block left
// no trace.  Give each but one a block of its own around its uses.
static void split_names(Func *f)
{
    for (int i = 0; i < f->nl; i++) {
        for (int k = 0; k < f->nl; k++) {
            Local *a = &f->l[i], *b = &f->l[k];
            u32 lo = 0, hi = 0;
            if (i == k || !eq(a->name, b->name) || a->block != b->block || a->hidden || b->hidden || a->reg >= 0) {
                continue;
            }
            for (u32 at = f->addr; at < f->addr + f->size; at += 4) {
                u32 w = insn(at);
                int off = a->slot + fn_frame, n = size_of(a->type);
                if (RS(w) == 30 && OP(w) >= 8 && OP(w) != 15 && IMM(w) >= off && IMM(w) < off + (n ? n : 4) && at >= a->lo && at < a->hi) {
                    lo = lo ? lo : at;
                    hi = at + 4;
                }
            }
            if (!lo) {
                continue;                                  // not used: this one can stay
            }
            for (u32 at = lo; at >= f->addr; at -= 4) {    // whole statements
                lo = at;
                if (note_at(f->file, at) >= 0) {
                    break;
                }
            }
            while (hi < f->addr + f->size && note_at(f->file, hi) < 0) {
                hi += 4;
            }
            GROW(f->b, f->nb, f->cb);
            f->b[f->nb] = (Scope) { lo, hi, -1, false, false };
            a->block = f->nb++;
            a->lo = lo;
            a->hi = hi;
            break;
        }
    }
    bool any = false;
    for (int i = 1; i < f->nb; i++) {
        any |= f->b[i].parent < 0;
    }
    for (int i = 1; i < f->nb; i++) {                      // blocks don't overlap: what starts inside one ends inside it
        for (int k = 1; k < f->nb && f->b[i].parent < 0 && !f->b[i].lost; k++) {
            Scope *s = &f->b[i], *q = &f->b[k];
            if (k == i || q->lost || q->lo >= s->hi || q->hi <= s->lo) {
                continue;
            }
            if (q->lo > s->lo && q->hi > s->hi) {
                s->hi = q->hi;
            } else if (q->lo < s->lo && q->hi < s->hi) {
                s->lo = q->lo;
            }
            for (int v = 0; v < f->nl; v++) {
                if (f->l[v].block == i) {
                    f->l[v].lo = s->lo;
                    f->l[v].hi = s->hi;
                }
            }
        }
    }
    for (int i = 1; i < f->nb && any; i++) {               // the smallest block around each one, now that there are more
        Scope *s = &f->b[i];
        s->parent = 0;
        for (int k = 1; k < f->nb; k++) {
            Scope *q = &f->b[k], *p = &f->b[s->parent];
            bool around = q->lo <= s->lo && q->hi >= s->hi && (q->lo < s->lo || q->hi > s->hi || k < i);
            if (k != i && around && (!s->parent || q->hi - q->lo < p->hi - p->lo)) {
                s->parent = k;
            }
        }
    }
}

// The parameters of an inline function start out in registers even at -O0.  One that ends up on the stack comes after the
// locals, isn't stored when nothing uses it, and is fetched into a register of its own.
static bool looks_inline(Func *f, bool file_has_some)
{
    int own = 0, shared = 0, first_local = fn_frame;

    if (!f->np) {
        return false;
    }
    for (int i = 0; i < f->nl; i++) {
        first_local = !f->l[i].hidden && f->l[i].reg < 0 && f->l[i].slot + fn_frame < first_local ? f->l[i].slot + fn_frame : first_local;
    }
    for (int i = 0; i < f->np; i++) {
        int slot = f->p[i].slot + fn_frame;
        bool stored = false;
        if (f->p[i].reg >= 0 || f->p[i].arg > 11 || is_struct(f->p[i].type) || size_of(f->p[i].type) != 4) {
            return false;
        }
        for (u32 a = f->addr; a < f->addr + 80 && a < f->addr + f->size; a += 4) {
            stored |= OP(insn(a)) == 43 && RS(insn(a)) == 30 && RT(insn(a)) == (u32) f->p[i].arg && IMM(insn(a)) == slot;
        }
        if (!stored || slot > first_local) {
            return true;
        }
        for (u32 a = f->addr; a + 8 < f->addr + f->size; a += 4) {
            u32 w = insn(a), x = insn(a + 4);
            if (OP(w) == 35 && RS(w) == 30 && IMM(w) == slot && OP(x) == 35 && RS(x) == RT(w)) {
                own += RT(x) < RT(w);              // v1 for the address although v0 is free
                shared += RT(x) == RT(w);
            }
        }
    }
    return file_has_some && own > 0 && !shared;
}

// f(char *s, ...) saves all the argument registers after its own parameters
static void find_varargs(void)
{
    for (int i = 0; i < n_funcs; i++) {
        Func *f = funcs[i];
        u32 saved = 0, all = 0;
        for (u32 a = f->addr; a < f->addr + 120 && a < f->addr + f->size; a += 4) {
            u32 w = insn(a);
            saved |= OP(w) == 63 && RS(w) == 30 ? 1u << RT(w) : 0;
        }
        for (int r = 4 + f->np; r < 12; r++) {
            all |= 1u << r;
        }
        f->varargs = f->np && all && (saved & all) == all;
    }
}

static bool has_inline(File *f)
{
    if (!f->inlines) {
        f->inlines = 1;
        for (int i = 0; i < f->nf; i++) {
            for (int k = 0; k < f->f[i]->np; k++) {
                f->inlines = f->f[i]->p[k].reg >= 0 ? 2 : f->inlines;
            }
        }
    }
    return f->inlines == 2;
}

// Stack space is given out in the order of the declarations.  In three functions the debug info lists them in another order.
static void order_by_stack(Func *f)
{
    f->reordered = false;
    for (bool again = true; again;) {
        again = false;
        for (int i = 0; i < f->nl; i++) {
            for (int k = 0; k < f->nl; k++) {
                Local *a = &f->l[i], *b = &f->l[k];
                if (!a->block && !b->block && a->reg < 0 && b->reg < 0 && !a->hidden && !b->hidden && a->order < b->order && a->slot > b->slot) {
                    int t = a->order;
                    a->order = b->order;
                    b->order = t;
                    again = f->reordered = true;
                }
            }
        }
    }
}

// Does the code at an address follow a test, as the first statement under an if or in a loop does?  A case doesn't
static bool below_test(u32 a)
{
    u32 to, w = insn(a - 8);

    if (OP(w) == 4 && !RS(w) && !RT(w)) {                  // a test around a jump
        return branch_kind(a - 16, &to) == B_COND && to == a;
    }
    return branch_kind(a - 8, &to) == B_COND && to != a;
}

// A nested block with variables leaves a record without code for its first line and one for its closing brace.  Which
// variables are in it isn't recorded: take those that nothing outside uses.
static void nested_by_lines(Func *f)
{
    const File *file = &files[f->file];
    int from = note_at(f->file, f->addr), end = from;
    u32 *lo = mem(sizeof(u32) * (f->nl + 1)), *hi = mem(sizeof(u32) * (f->nl + 1));

    while (end >= 0 && end < file->nl && file->line[end].addr < f->addr + f->size) {
        end++;
    }
    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a);
        for (int i = 0; i < f->nl && RS(w) == 30 && OP(w) >= 8 && OP(w) != 15; i++) {
            if (!f->l[i].block && covers(&f->l[i], IMM(w))) {
                lo[i] = lo[i] ? lo[i] : a;
                hi[i] = a + 4;
            }
        }
    }
    for (int i = end - 2; from >= 0 && i > from; i--) {   // from the last: variables of an earlier block stand before those of a later one
        const Line *p = &file->line[i];
        bool first = p->addr != p[-1].addr && p[1].addr == p->addr && p[1].line > p->line;
        if (!first || p->addr <= f->addr + 16 || p[-1].line >= p->line || p[-1].addr == f->addr || !below_test(p->addr)) {
            continue;                                      // the first record after the function's own is a declaration at the top
        }
        int most = p[1].line;
        for (int k = i + 2; k + 1 < end; k++) {
            const Line *q = &file->line[k];
            if (q->line < p->line) {
                break;                                     // out of the block
            }
            bool last = q[1].addr == q->addr && q->line > most && (q[1].line > q->line || q[1].line < p->line);
            most = q->line > most ? q->line : most;
            if (!last) {
                continue;
            }
            int least = f->nl, n = 0, after = 0;
            for (int v = 0; v < f->nl; v++) {
                bool in = !f->l[v].block && lo[v] >= p->addr && hi[v] <= q->addr && lo[v];
                least = in && v < least ? v : least;
                n += in;
                after += !in && v > least && (f->l[v].block ? f->b[f->l[v].block].lo <= p->addr : lo[v] != 0);
            }
            if (!n || after) {
                continue;
            }
            int b = add_block(f, p->addr, q->addr);
            for (int v = least; v < f->nl; v++) {
                if (!f->l[v].block && lo[v]) {
                    f->l[v].block = b;
                    f->l[v].lo = f->b[b].lo;
                    f->l[v].hi = f->b[b].hi;
                }
            }
            break;
        }
    }
}

static void prepare(Func *f)
{
    fn = f;
    fn_frame = 0;
    fn_ret = f->addr + f->size - 4;
    problems = 0;
    problem_text = NULL;
    n_labels = c_labels = 0;
    labels = NULL;
    n_all = c_all = 0;
    all_nodes = NULL;
    narrow = 0;
    for (int i = 0; i < f->np; i++) {
        f->p[i].used = false;
    }
    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a);
        if ((w & 0xFFFF0000) == 0x27BD0000 && IMM(w) < 0 && !fn_frame) {
            fn_frame = -IMM(w);
        }
        if (w == 0x03C0E82D) {                             // move sp, fp
            fn_ret = a;
        }
    }
    if (is_struct(f->ret) && size_of(f->ret) > 8 && (insn(fn_ret - 4) & 0xFFFF0000) == 0x8FC20000) {
        fn_ret -= 4;                                       // returns the address of the result
    }
    // the registers parameters arrive in
    int nr = 4 + (is_struct(f->ret) && size_of(f->ret) > 8), nf = 44;
    f->is_inline = f->np > 0;
    for (int i = 0; i < f->np; i++) {
        bool flt = is_float(f->p[i].type) && size_of(f->p[i].type) == 4;
        f->p[i].arg = flt ? nf++ : nr++;
        f->is_inline &= f->p[i].reg >= 0;                  // only an inline function keeps them all in registers
    }
    for (int i = 0; i < f->nl; i++) {                      // T p by value: the caller passes an address, kept in "T *p"
        f->l[i].hidden = false;
        for (int k = 0; k < f->np; k++) {
            f->l[i].hidden |= eq(f->l[i].name, f->p[k].name) && is_struct(f->p[k].type) && is_ptr(f->l[i].type);
        }
    }
    f->is_inline |= looks_inline(f, has_inline(&files[f->file]));
    if (f->by_marks && f->nb == 1) {
        for (int i = 0; i < f->nmark; i++) {
            GROW(f->b, f->nb, f->cb);
            f->b[f->nb++] = (Scope) { f->mark[i].lo, f->mark[i].hi, f->mark[i].parent + 1, false, false };
        }
        for (int i = 0; i < f->nl; i++) {
            f->l[i].block = i < f->marked_nl ? f->marked_l[i] : 0;
        }
        for (int i = 0; i < f->ns; i++) {
            f->s[i]->block = i < f->marked_ns ? f->marked_s[i] : 0;
        }
        f->split = f->marked_split;
    }
    place_variables(f);
    place_the_rest(f);
    split_by_slots(f);
    move_blocks(f);
    nested_by_lines(f);
    split_names(f);
    order_by_stack(f);
    for (int i = 0; i < f->nl; i++) {
        f->l[i].touched = false;
    }
    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a);
        Local *l = RS(w) == 30 && OP(w) >= 8 && OP(w) != 15 ? slot_owner(IMM(w), a) : NULL;
        if (l) {
            l->touched = true;
        }
    }
}

// The parts of a braced initialiser that is computed
static const char *braced(Type *t, const Node *n, int off)
{
    Type *s = strip(t);
    const char *r = "";
    int last = -1;

    if (!is_array(t) && !is_struct(t)) {
        const char *r = NULL;
        for (int i = 0; i < n->nargs; i++) {
            Node *v = n->arg[i];
            int in = off - n->at[i];
            if (v->op == N_LOAD && v->a->op == N_ADDR && !var_at(v->a->k, fn->file) && at(v->a->k) && in >= 0 && in < v->size) {
                r = value_text(t, at(v->a->k + in), 1);    // copied from a constant without a name
            } else if (in == 0 && v->op != N_INIT) {
                r = convert(rv(v, t), t).s;
            }
        }
        return r;
    }
    if (is_array(t)) {
        int one = size_of(s->sub), count = one ? size_of(t) / one : 0;
        const char **v = mem(sizeof(*v) * (count + 1));
        for (int i = 0; i < count; i++) {
            v[i] = braced(s->sub, n, off + i * one);
            last = v[i] ? i : last;
        }
        for (int i = 0; i <= last; i++) {
            r = fmt("%s%s%s", r, i ? ", " : "", v[i] ? v[i] : is_array(s->sub) || is_struct(s->sub) ? "{ 0 }" : "0");
        }
    } else {
        const char **v = mem(sizeof(*v) * (s->nm + 1));
        for (int i = 0; i < s->nm; i++) {
            v[i] = braced(s->m[i].type, n, off + s->m[i].off / 8);
            last = v[i] ? i : last;
        }
        for (int i = 0; i <= last; i++) {
            r = fmt("%s%s%s", r, i ? ", " : "", v[i] ? v[i] : is_array(s->m[i].type) || is_struct(s->m[i].type) ? "{ 0 }" : "0");
        }
    }
    if (last < 0 && off) {                                 // cleared on its own: it was written out as { 0 }
        for (int i = 0; i < n->nargs; i++) {
            if (n->at[i] == off && n->arg[i]->op == N_INIT) {
                return "{ 0 }";
            }
        }
        return NULL;
    }
    return last < 0 ? "{ 0 }" : fmt("{ %s }", r);
}

// Is this statement the initialiser of a variable's declaration?  2: it can't be anything else, 1: it could be
static int is_initialiser(const St *s, Local **which)
{
    Local *l;

    if ((s->kind != S_COPY && s->kind != S_STORE) || s->to->op != N_FRAME) {
        return 0;
    }
    l = slot_owner(s->to->k, s->addr);
    if (!l || l < fn->l || l >= fn->l + fn->nl) {
        return 0;
    }
    *which = l;
    if (s->to->k != l->slot + fn_frame) {                  // the rest of char s[8] = "abc" is cleared
        return s->e->op == N_INIT && s->to->k + s->size == l->slot + fn_frame + size_of(l->type) ? 2 : 0;
    }
    if (s->e->op == N_INIT) {
        return 2;
    }
    if (s->kind == S_COPY && s->e->op == N_ADDR && !var_at(s->e->k, fn->file) && at(s->e->k)) {
        return 2;                                          // a constant without a name
    }
    if (s->kind == S_STORE && s->size < size_of(l->type)) {// the start of a short string
        return s->next && s->next->kind == S_COPY && s->next->e->op == N_INIT && s->next->to->op == N_FRAME && slot_owner(s->next->to->k, s->next->addr) == l ? 2 : 0;
    }
    return s->size == size_of(l->type) && !l->init;
}

static St *without_else(St *s)
{
    for (St *q = s; q && !old_compiler; q = q->next) {
        q->body = without_else(q->body);
        q->other = without_else(q->other);
        q->init = without_else(q->init);
        if (q->kind == S_IF && q->body && q->other && leaves(q->body) && !(q->other->kind == S_IF && !q->other->next)) {
            St *end = q->other;
            while (end->next) {
                end = end->next;
            }
            end->next = q->next;
            q->next = q->other;
            q->other = NULL;
        }
    }
    return s;
}

static St *initialisers(St *s)
{
    St *last = NULL, *first, **tail = &first;
    Local *l = NULL;
    int order = -1, n = 0, bad = 0, line = 0;
    static int depth;
    bool head = !depth;                                    // still among the declarations

    depth++;
    for (St *q = s; q; q = q->next) {
        q->body = initialisers(q->body);
        q->other = initialisers(q->other);
        int kind = is_initialiser(q, &l);
        if (kind == 2) {
            last = q;
            line = q->line;
        } else if (head && kind && declared_with_value(q, l, &line)) {
            last = q;
        } else {
            head = false;
        }
    }
    depth--;
    for (St *q = s; q && last; q = q->next) {              // whatever comes before one must be one as well
        n++;
        if (!is_initialiser(q, &l)) {
            bad++;
        } else {
            bad += l->order < order;
            order = l->order;
        }
        if (q == last) {
            break;
        }
    }
    first = s;
    for (; s && last; s = s->next) {
        int kind = is_initialiser(s, &l);
        if (kind == 2 || (kind && !bad)) {
            int have = s->to->k - (l->slot + fn_frame);
            if (kind == 2 && bad) {
                problem("an initialiser after a statement");
            }
            if (have) {                                    // the zeros after a short string
                if (!l->init) {
                    problem("an initialiser in pieces");
                }
            } else if (s->e->op == N_INIT) {
                l->init = braced(l->type, s->e, 0);
            } else if (kind == 2 && (s->kind == S_COPY || s->size < size_of(l->type))) {
                u32 from = s->kind == S_COPY ? s->e->k : s->e->op == N_LOAD && s->e->a->op == N_ADDR ? s->e->a->k : 0;
                u8 *copy = mem(size_of(l->type) + 1);
                if (!from || !at(from)) {
                    problem("an initialiser in pieces");
                } else {
                    memcpy(copy, at(from), s->size);
                    l->init = value_text(l->type, copy, 1);
                }
            } else if (s->kind == S_COPY) {
                l->init = struct_value(s->e, s->size, l->type).s;
            } else {
                l->init = convert(rv(s->e, l->type), l->type).s;
            }
            l->used = true;
        } else {
            *tail = s;
            tail = &s->next;
        }
        if (s == last) {
            *tail = s->next;
            break;
        }
    }
    return first;
}

// An assert's text is the source of its condition.  A constant's name in it can't come from anywhere else: define it.
static char *macros;              // of the file so far
static const char *new_macros;

static void find_macros(St *s)
{
    for (; s; s = s->next) {
        if (s->kind == S_IF && s->e && s->body && !s->body->next && s->body->kind == S_CALL && s->body->e->f && eq(s->body->e->f->name, "__assert") && s->body->e->arg[2]->op == N_ADDR && is_const(oriented(s->e)->b)) {
            Node *e = oriented(s->e);
            const char *text = (const char *) at(s->body->e->arg[2]->k), *p = text ? text + strlen(text) : NULL;
            while (p && p > text && (isalnum((u8) p[-1]) || p[-1] == '_')) {
                p--;
            }
            if (p && isupper((u8) *p) && !eq(p, "NULL")) {
                i64 k = e->b->k + (strstr(text, "<=") && e->op == N_GE ? -1 : 0);
                char *line = fmt("#define %s %lld    // the name is in an assert's text\n", p, (long long) k);
                if (!macros || !strstr(macros, line)) {
                    macros = fmt("%s%s", macros ? macros : "", line);
                    new_macros = fmt("%s%s", new_macros, line);
                }
            }
        }
        find_macros(s->body);
        find_macros(s->other);
    }
}

// ---------------------------------------------------------------- what an earlier build of the drafts shows

static const char *built;         // the folder with its objects

typedef struct {
    int file;
    u8 *data;
    size_t size;
} Object;

static Object *objects;
static int n_objects, c_objects;

// The instructions of a function in the object of its file, or NULL
static const u8 *built_code(Func *f, u32 *size)
{
    Object *o = NULL;
    const char *name = files[f->file].name;

    for (int i = 0; i < n_objects; i++) {
        o = objects[i].file == f->file ? &objects[i] : o;
    }
    if (!o) {
        Object q = { f->file, NULL, 0 };
        q.data = read_file(fmt("%s/%.*s.o", built, (int) strlen(name) - 2, name), &q.size);
        GROW(objects, n_objects, c_objects);
        objects[n_objects] = q;
        o = &objects[n_objects++];
    }
    if (!o->data || o->size < 52) {
        return NULL;
    }
    const u8 *d = o->data, *sh = d + rd32(d + 32);
    int n = d[48] | d[49] << 8;
    for (int i = 0; i < n; i++) {
        const u8 *s = sh + 40 * i;
        if (rd32(s + 4) != 2) {
            continue;
        }
        const u8 *str = d + rd32(sh + 40 * rd32(s + 24) + 16);
        for (u32 k = 0; k < rd32(s + 20) / 16; k++) {
            const u8 *y = d + rd32(s + 16) + 16 * k;
            int in = y[14] | y[15] << 8;
            if ((y[12] & 15) == 2 && in && in < n && eq((const char *) str + rd32(y), f->name)) {
                *size = rd32(y + 8);
                return d + rd32(sh + 40 * in + 16) + rd32(y + 4);
            }
        }
    }
    return NULL;
}

// The compiler gives every value that lives across a branch a place on the stack, in the order of the source, even when
// the code that used it is deleted later.  So a draft whose code is right but whose places are further down lacks a test
// that left nothing else behind.
static void unseen_slots(Func *f)
{
    u32 size = 0, from = f->addr;
    const u8 *p = built ? built_code(f, &size) : NULL;
    int delta = 0, frame = 0, seen = 0;
    int *to = mem(sizeof(int) * (fn_frame + 1));
    u32 *first = mem(sizeof(u32) * (fn_frame + 1));

    if (!p || size < f->size) {
        return;
    }
    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a), x = rd32(p + a - f->addr);
        if (w >> 16 != x >> 16 && !(OP(w) == 2 || OP(w) == 3)) {
            return;                                        // different code
        }
        if ((RS(w) == 29 || RS(w) == 30) && OP(w) >= 8 && IMM(w) != IMM(x)) {
            if (RS(w) == 29) {
                frame = IMM(w) == -fn_frame ? IMM(x) - IMM(w) : frame;
            }
            seen = 1;
        }
        if (RS(w) == 30 && OP(w) >= 8 && IMM(w) >= 0 && IMM(w) < fn_frame && !first[IMM(w)]) {
            first[IMM(w)] = a;
            to[IMM(w)] = IMM(x);
        }
    }
    for (int off = 0, d = 0, was = 0; off < fn_frame && seen; off++) {
        if (first[off]) {
            d = off - to[off] - was;
            was += d;
        }
        if (d < 0) {
            put(1, fmt("// ?? the original gives out its stack in another order: see the statement at line %d", line_at(f->file, first[off])));
            problem("stack space in another order");
            return;
        }
    }
    for (int off = 0; off < fn_frame && seen; off++) {
        if (!first[off]) {
            continue;
        }
        int d = off - to[off] - delta;
        if (d) {
            put(1, fmt("// ?? the original gives out %d more bytes of its stack between lines %d and %d: a test whose body left no code,", d, line_at(f->file, from), line_at(f->file, first[off])));
            put(1, "// ?? such as if (x) { } around a debug print");
            problem("stack space for a test that left no code");
        }
        delta += d;
        from = first[off];
    }
    if (seen && frame > 0 && !delta) {
        put(1, fmt("// ?? the original's stack frame has %d more bytes, given out after line %d: a test whose body left no code,", frame, line_at(f->file, from)));
        put(1, "// ?? such as if (x) { } around a debug print");
        problem("stack space for a test that left no code");
    }
}

// Is there a block that no statement showed, with a variable whose name the function's own block has too?
static bool names_clash(const Func *f)
{
    for (int i = 0; i < f->nl; i++) {
        int b = f->l[i].block;
        for (int k = 0; b && !f->b[b].open && !f->b[b].lost && k < f->nl; k++) {
            int c = f->l[k].block;
            if (k != i && (!c || (!f->b[c].open && !f->b[c].lost)) && eq(f->l[i].name, f->l[k].name)) {
                return true;
            }
        }
    }
    return false;
}

static void write_function(Func *f)
{
    St *flow, *body;
    char *text = NULL;
    size_t size = 0;
    FILE *real = dest;
    int line0 = out_line;

    prepare(f);
    digit_of = NULL;
    const char *banner = fmt("/*\n================\n%s\n================\n*/", f->name);
    if (!f->size) {
        put(0, banner);
        problem("no code");
        return;
    }
    flow = build_flow(f->addr);
    body = run_function(flow);
    recount(body);
    body = shape(body, NULL);
    new_macros = "";
    char *known = macros;
    find_macros(body);
    body = loops(body);
    for (int i = 0; i < f->nl; i++) {
        f->l[i].init = NULL;
    }
    body = by_room(without_else(idle_compares(body)), &(Ends) { is_void(f->ret) ? S_RETURN : 0, line_at(f->file, f->addr + f->size - 4), 0, true });
    body = initialisers(body);
    // the body first: it says which locals are used
    dest = open_memstream(&text, &size);
    line0 = out_line;
    last_line = 0;
    scope_now = 0;
    print_chain(body, 1, true, 0);
    fclose(dest);
    dest = real;
    out_line = line0;
    if (!f->by_marks && f->nmark && names_clash(f)) {      // the variables' uses don't give their blocks away
        f->by_marks = true;
        f->nb = 1;
        macros = known;
        write_function(f);
        return;
    }
    if (new_macros[0]) {
        put(0, new_macros);
    }
    put(0, banner);
    put(0, prototype(f));
    put(0, "{");
    for (int i = 1; i < f->nb; i++) {                      // a block that no statement showed: declare its variables here
        if (!f->b[i].open && !f->b[i].lost) {
            for (int k = 0; k < f->nl; k++) {
                f->l[k].block = f->l[k].block == i ? 0 : f->l[k].block;
            }
            for (int k = 0; k < f->ns; k++) {
                f->s[k]->block = f->s[k]->block == i ? 0 : f->s[k]->block;
            }
        }
    }
    line0 = out_line;
    print_variables(0, 1);
    if (f->reordered) {
        put(1, "// the debug info lists these variables in another order; this is the order of their stack space");
    }
    unseen_slots(f);
    for (int i = 1; i < f->nb; i++) {
        if (f->b[i].lost) {                                // a block whose code is gone: its variables share stack space with others
            f->b[i].open = true;
            put(1, "{");
            print_variables(i, 2);
            put(1, "}");
        }
    }
    if (out_line > line0 && text && text[0]) {
        put(0, "");
    }
    for (char *p = text; p && *p; p++) {
        out_line += *p == '\n';
    }
    fputs(text ? text : "", dest);
    free(text);
    put(0, "}");
}

// ---------------------------------------------------------------- whole files

static const char **skipped;
static int n_skipped, c_skipped;

static bool is_skipped(const char *name)
{
    for (int i = 0; i < n_skipped; i++) {
        if (eq(skipped[i], name)) {
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- what the shared headers don't have

static char *headers;             // functions.h and globals.h

static bool in_header(const char *name)
{
    size_t n = strlen(name);

    for (char *p = headers; p && (p = strstr(p, name)); p += n) {
        if ((p[-1] == ' ' || p[-1] == '*') && p[n] == '(') {
            char *line = p;
            while (line > headers && line[-1] != '\n') {
                line--;
            }
            if (line[0] != '/') {
                return true;
            }
        }
    }
    return false;
}

static bool same_struct(Type *a, Type *b)
{
    a = strip(a);
    b = strip(b);
    if (a->kind != b->kind || a->size != b->size || a->nm != b->nm) {
        return false;
    }
    for (int i = 0; i < a->nm; i++) {
        if (!eq(a->m[i].name, b->m[i].name) || a->m[i].off != b->m[i].off) {
            return false;
        }
    }
    return true;
}

// The structures files give each typedef name. Nearly always one; when two files disagree, types.h has the one most
// files use, or none when each has only one file.
typedef struct {
    const char *name;
    Type *type;
    int users;
    bool rival;                   // another structure has the same name
} Variant;

static Variant *variants;
static int n_variants, c_variants;

static void find_variants(void)
{
    static int first[65536];                               // variant number + 1, by hash of the name

    for (int i = 0; i < n_files; i++) {
        for (int k = 0; k < files[i].nn; k++) {
            Type *t = files[i].named[k];
            u32 h = 5381;
            bool old = false, rival = false;
            if (t->is_tag || !is_struct(t)) {
                continue;
            }
            for (const char *p = t->name; *p; p++) {
                h = h * 33 + (u8) *p;
            }
            for (h &= 65535; first[h] && !old; h = (h + 1) & 65535) {
                Variant *v = &variants[first[h] - 1];
                if (eq(v->name, t->name) && same_struct(v->type, t)) {
                    v->users++;
                    old = true;
                } else if (eq(v->name, t->name)) {
                    v->rival = rival = true;
                }
            }
            if (!old) {
                GROW(variants, n_variants, c_variants);
                variants[n_variants++] = (Variant) { t->name, t, 1, rival };
                first[h] = n_variants;
            }
        }
    }
}

static Type *find_shared(const char *name)                 // the definition types.h has, when there are several
{
    Variant *best = NULL;

    for (int i = 0; i < n_variants; i++) {
        if (eq(variants[i].name, name) && variants[i].users > 1 && (!best || variants[i].users > best->users)) {
            best = &variants[i];
        }
    }
    return best ? best->type : NULL;
}

static Type **own_types(File *f, int *n)
{
    Type **own = NULL;
    int cap = 0;

    *n = 0;
    for (int i = 0; i < n_variants; i++) {
        for (int k = 0; k < f->nn && variants[i].rival; k++) {
            Type *t = f->named[k], *shared;
            if (t->is_tag || !eq(t->name, variants[i].name) || !same_struct(t, variants[i].type)) {
                continue;
            }
            shared = find_shared(t->name);
            if (!shared || !same_struct(shared, t)) {
                GROW(own, *n, cap);
                own[(*n)++] = t;
            }
            break;
        }
    }
    return own;
}

static char *struct_text(Type *t)
{
    Type *s = strip(t);
    char *r = fmt("typedef %s {\n", s->kind == T_UNION ? "union" : "struct");

    for (int i = 0; i < s->nm; i++) {
        Member *b = &s->m[i];
        bool field = b->bits != size_of(b->type) * 8 && !is_array(b->type) && !is_struct(b->type);
        char *d = fmt("    %s%s;", declare(b->type, b->name), field ? fmt(" : %d", b->bits) : alignment(s, i));
        r = fmt("%s%-52s// 0x%X\n", r, d, b->off / 8);
    }
    return fmt("%s} %s;    // 0x%X bytes", r, t->name, s->size);
}

static int total, clean, total_problems;
static FILE *map, *notes_out;

static bool type_has_name(Type *t)
{
    while (t && !t->name && (t->kind == T_ALIAS || t->kind == T_ARRAY || t->kind == T_PTR || t->kind == T_CONST)) {
        t = t->sub;
    }
    return !t || t->name || (t->kind != T_STRUCT && t->kind != T_UNION && t->kind != T_ENUM);
}

// A call without a prototype passes a float as a double, in an integer register.  A prototype for all files would change
// that, so the file has to hide it.
static const char *reason[8192];  // by number of the function

static void without_prototype(Func *g, const Func *caller, const char *why)
{
    int i = 0;

    while (i < n_funcs - 1 && funcs[i] != g) {
        i++;
    }
    if (!g->undeclared && i < 8192) {
        reason[i] = fmt("%s in %s", why, caller->name);
    }
    g->undeclared = true;
}

// Helpers from a header next to the source file, such as movie_in.h: src/ has it, so the draft includes it
static char *beside[16], *beside_name[16];
static int n_beside;

static void read_beside(const File *f)
{
    const char *slash = strrchr(f->name, '/');
    char *folder = fmt("src/%.*s", slash ? (int) (slash - f->name) : 0, f->name);
    DIR *d = opendir(folder);

    n_beside = 0;
    for (struct dirent *e; d && (e = readdir(d)) != NULL && n_beside < 16;) {
        size_t n = strlen(e->d_name);
        if (n > 2 && eq(e->d_name + n - 2, ".h")) {
            beside_name[n_beside] = fmt("%s", e->d_name);
            beside[n_beside++] = (char *) read_file(fmt("%s/%s", folder, e->d_name), NULL);
        }
    }
    if (d) {
        closedir(d);
    }
}

static int header_with(const Func *g)                      // -> the number of the header that defines it, or -1
{
    size_t n = strlen(g->name);

    for (int i = 0; i < n_beside; i++) {
        for (char *p = beside[i]; p && (p = strstr(p, g->name)); p += n) {
            char *line = p;
            while (line > beside[i] && line[-1] != '\n') {
                line--;
            }
            if (p[n] == '(' && !strncmp(line, g->is_static ? "static inline " : "inline ", g->is_static ? 14 : 7)) {
                return i;
            }
        }
    }
    return -1;
}

static void find_undeclared(File *f)
{
    for (int i = 0; i < n_funcs; i++) {
        funcs[i]->undeclared = false;
    }
    for (int i = 0; i < f->nf; i++) {
        u32 lo = f->f[i]->addr, hi = lo + f->f[i]->size;
        for (u32 a = lo; a < hi; a += 4) {
            u32 w = insn(a);
            Func *g = OP(w) == 3 ? func_at(w << 2 & 0xFFFFFFC) : NULL;
            bool any = false, loaded = false;
            if (g && g->file != f - files && is_float(g->ret) && size_of(g->ret) == 4 && (insn(a + 8) & 0xFFFF07FF) == 0x44820000) {
                without_prototype(g, f->f[i], "its result is taken for an int");
            }
            for (int k = 0; g && k < g->np; k++) {
                any |= is_float(g->p[k].type) && size_of(g->p[k].type) == 4;
            }
            if (!any || g->file == f - files) {
                continue;
            }
            for (u32 b = a + 4; b >= lo && !loaded; b -= 4) {
                u32 x = insn(b);
                if (b < a && OP(x) == 3) {
                    break;
                }
                loaded |= (OP(x) == 49 && RT(x) == 12) || (OP(x) == 17 && RS(x) == 4 && RD(x) == 12) || (OP(x) == 17 && RS(x) >= 16 && SA(x) == 12 && FN(x) < 48);
            }
            if (!loaded) {
                without_prototype(g, f->f[i], "a float goes to it as a double");
            }
        }
    }
}

// The debug info lists a variable that the compiler left out: another file's data starts at its address
static bool has_no_data(const Var *v)
{
    for (int i = 0; i < n_vars; i++) {
        if (var_table[i]->addr == v->addr && v->addr && var_table[i]->file > v->file && var_table[i]->is_static && v->is_static) {
            return true;
        }
    }
    return false;
}

// Does anything above a function in its file call it or take its address?  Only then it needs a prototype there
static bool used_before(const File *f, int number)
{
    u32 to = f->f[number]->addr;

    for (int i = 0; i < f->nv; i++) {
        const u8 *p = at(f->v[i]->addr);
        for (int k = 0; p && k + 4 <= (int) f->v[i]->size; k += 4) {
            if (rd32(p + k) == to) {
                return true;
            }
        }
    }
    for (int i = 0; i < number; i++) {
        u32 high[32] = { 0 };
        for (u32 a = f->f[i]->addr; a < f->f[i]->addr + f->f[i]->size; a += 4) {
            u32 w = insn(a);
            if (OP(w) == 3 && (w << 2 & 0xFFFFFFC) == (to & 0xFFFFFFC)) {
                return true;
            }
            if (OP(w) == 15) {
                high[RT(w)] = w << 16;
            } else if (OP(w) == 9 && high[RS(w)] && high[RS(w)] + IMM(w) == to) {
                return true;
            }
        }
    }
    return false;
}

// The record of a variable with an initial value stands before the first function that follows its definition; that of one
// without stands behind the last function.
static bool between(const File *f, const Var *v)
{
    return v->valued && v->after > 0 && v->after < f->nf && !v->first;
}

static bool uses(const Func *f, const Var *v)              // does the function's code have the address?
{
    u32 high[32] = { 0 };

    for (u32 a = f->addr; a < f->addr + f->size; a += 4) {
        u32 w = insn(a), to;
        int op = OP(w);
        if (op == 15) {
            high[RT(w)] = w << 16;
        } else if (op >= 8) {
            to = RS(w) == 28 ? gp_value + IMM(w) : high[RS(w)] ? high[RS(w)] + IMM(w) : 0;
            if (to && to >= v->addr && to < v->addr + (v->size ? v->size : 4)) {
                return true;
            }
        }
    }
    return false;
}

static bool has_function(const char *name);
static const char *done;          // the folder with the finished source
static const char *finished;      // the finished part of the file being written, or NULL

// Reads the finished source of a file.  -> false when nothing is left of it to draft
static bool read_finished(const File *f)
{
    char *path = fmt("%s/%s", done ? done : "", f->name);
    struct stat st;

    finished = NULL;
    if (!done || stat(path, &st)) {
        return true;
    }
    finished = (const char *) read_file(path, NULL);
    read_beside(f);
    for (int i = 0; i < f->nf; i++) {
        if (!has_function(f->f[i]->name) && header_with(f->f[i]) < 0) {
            return true;
        }
    }
    return false;
}

static bool has_function(const char *name)                 // the banner of every function has its name
{
    return finished && strstr(finished, fmt("\n================\n%s\n", name));
}

static bool has_variable(const char *name)                 // a line at the left edge that declares it
{
    size_t n = strlen(name);

    for (const char *p = finished; p && (p = strstr(p, name)) != NULL; p += n) {
        const char *line = p;
        while (line > finished && line[-1] != '\n') {
            line--;
        }
        if (line != p && isalpha((u8) line[0]) && (p[-1] == ' ' || p[-1] == '*') && strchr("[;= ", p[n]) && !memchr(line, '=', p - line) && !memchr(line, '(', p - line)) {
            return true;
        }
    }
    return false;
}

static void write_file(File *f)
{
    Var **v = mem(sizeof(*v) * (f->nv + 1));
    bool any = false;
    static Func nowhere;
    Type **own;
    int n_own;

    out_line = 0;
    macros = NULL;
    put(0, fmt("// %s -- draft%s", strrchr(f->name, '/') ? strrchr(f->name, '/') + 1 : f->name, finished ? " of what isn't in the finished file yet" : ""));
    put(0, "");
    own = own_types(f, &n_own);
    for (int i = 0; i < n_own; i++) {
        if (find_shared(own[i]->name)) {
            put(0, fmt("#define %s Shared%s    // types.h has the other files' %s", own[i]->name, own[i]->name, own[i]->name));
        }
    }
    find_undeclared(f);
    char *names = "";
    int hiding = 0;
    for (int i = 0; i < n_funcs; i++) {
        hiding += funcs[i]->undeclared;
    }
    for (int i = 0, k = 0; i < n_funcs; i++) {
        if (funcs[i]->undeclared) {
            names = fmt("%s%s%s (%s)", names, !k ? "" : k == hiding - 1 ? " and " : ", ", funcs[i]->name, i < 8192 ? reason[i] : "");
            k++;
        }
    }
    if (hiding) {
        char *t = fmt("// RULE-EXCEPTION: R25, the original called %s without a prototype. functions.h has %s, so the function%s another name while the headers are read", names, hiding > 1 ? "them" : "one", hiding > 1 ? "s get" : " gets");
        while (strlen(t) > 120) {                          // words up to the edge
            int at = 120;
            while (t[at] != ' ') {
                at--;
            }
            put(0, fmt("%.*s", at, t));
            t = fmt("// %s", t + at + 1);
        }
        put(0, t);
    }
    for (int i = 0; i < n_funcs; i++) {
        if (funcs[i]->undeclared) {
            put(0, fmt("#define %s %s_with_prototype", funcs[i]->name, funcs[i]->name));
        }
    }
    int *given = mem(sizeof(int) * (f->nf + 1));
    bool with[16] = { false };
    read_beside(f);
    for (int i = 0; i < f->nf; i++) {
        given[i] = header_with(f->f[i]);
        if (given[i] >= 0) {
            with[given[i]] = true;
        }
    }
    put(0, "#include \"common.h\"");
    for (int i = 0; i < n_funcs; i++) {
        if (funcs[i]->undeclared) {
            put(0, fmt("#undef %s", funcs[i]->name));
        }
    }
    for (int i = 0; i < n_own; i++) {
        if (find_shared(own[i]->name)) {
            put(0, fmt("#undef %s", own[i]->name));
        }
    }
    for (int i = 0; i < n_beside; i++) {
        if (with[i]) {
            put(0, fmt("#include \"%s\"", beside_name[i]));
        }
    }
    put(0, "");
    for (int i = 0; i < n_own; i++) {
        put(0, struct_text(own[i]));
        put(0, "");
    }
    for (int i = 0; i < f->nf; i++) {
        prepare(f->f[i]);
        if (given[i] < 0 && !has_function(f->f[i]->name) && (f->f[i]->is_static || !in_header(f->f[i]->name)) && used_before(f, i)) {
            put(0, fmt("%s;", prototype(f->f[i])));
            any = true;
        }
    }
    if (any) {
        put(0, "");
    }
    nowhere = (Func) { .name = "", .ret = &type_void, .file = f - files };
    fn = &nowhere;
    memcpy(v, f->v, sizeof(*v) * f->nv);
    for (int i = 0; i < f->nv; i++) {
        v[i]->early = v[i]->first = false;
        for (int k = 0; k < v[i]->after && between(f, v[i]) && v[i]->is_static && !v[i]->early; k++) {
            v[i]->early = uses(f->f[k], v[i]);
        }
    }
    problems = 0;
    problem_text = NULL;
    char **text = mem(sizeof(*text) * (f->nv + 1));
    for (int i = 0; i < f->nv; i++) {
        defining = v[i];
        text[i] = has_no_data(v[i]) ? fmt("// ?? %s%s;    not used, and the original has no data for it", v[i]->is_static ? "static " : "", declare(v[i]->type, v[i]->name)) : variable_text(v[i], 0);
        if (has_no_data(v[i])) {
            problem("a variable without data");
        }
    }
    defining = NULL;
    for (int i = 0; i < f->nv; i++) {                      // a type without a name can't be declared twice: define it first
        if (v[i]->early && !type_has_name(v[i]->type)) {
            Var *w = v[i];
            char *t = text[i];
            for (int k = i; k > 0; k--) {
                v[k] = v[k - 1];
                text[k] = text[k - 1];
            }
            v[0] = w;
            text[0] = t;
            w->early = false;
            w->first = true;
        }
    }
    for (int i = 0; i < f->nv; i++) {
        if (v[i]->early) {                                 // an initialiser above its definition names it
            put(0, fmt("%s;", fmt("%s%s", v[i]->is_static ? "static " : "extern ", declare(v[i]->type, v[i]->name))));
        }
    }
    for (int i = 0; i < f->nv; i++) {
        if (!between(f, v[i]) && !has_variable(v[i]->name)) {
            put(0, text[i]);
        }
    }
    if (problems && notes_out) {
        fprintf(notes_out, "%s\t(variables)\t%d\t%s\n", f->name, problems, problem_text);
    }
    total_problems += problems;
    for (int i = 0; i < f->nf; i++) {
        int from;
        for (int k = 0; k < f->nv; k++) {                  // the globals whose record stands here
            if (between(f, v[k]) && v[k]->after == i && !has_variable(v[k]->name)) {
                put(0, "");
                put(0, text[k]);
            }
        }
        if (is_skipped(f->f[i]->name) || has_function(f->f[i]->name)) {
            continue;
        }
        if (given[i] >= 0) {
            total++;
            clean++;
            continue;
        }
        put(0, "");
        from = out_line + 1;
        write_function(f->f[i]);
        total++;
        clean += !problems;
        total_problems += problems;
        if (map) {
            fprintf(map, "%s\t%d\t%d\t%s\n", f->name, from, out_line, f->f[i]->name);
        }
        if (notes_out && problems) {
            fprintf(notes_out, "%s\t%s\t%d\t%s\n", f->name, f->f[i]->name, problems, problem_text);
        }
    }
}

// ---------------------------------------------------------------- the score

static void report(const char *dir)
{
    static const int band[] = { 64, 128, 256, 512, 1024, 2048, 4096, 1 << 30 };
    int count_[8] = { 0 }, good[8] = { 0 }, same_size[8] = { 0 }, bytes = 0, all_bytes = 0, n = 0, m_ = 0, declare_lines = 0;
    char *t = (char *) read_file(fmt("%s/compare.txt", dir), NULL);
    char *skip = (char *) read_file(fmt("%s/skip.txt", dir), NULL);
    int n_skip = 0;

    if (!t) {
        die("no %s/compare.txt", dir);
    }
    for (char *p = skip; p && *p; p++) {
        n_skip += *p == '\n';
    }
    for (char *line = strtok(t, "\r\n"); line; line = strtok(NULL, "\r\n")) {
        char state[16], file[128], name[128];
        int bad = 0, of = 0;
        if (strncmp(line, "  DECLARE", 9) == 0) {
            declare_lines++;
        }
        if (sscanf(line, " %15s %127s %127s (%d of %d", state, file, name, &bad, &of) < 3 || (!eq(state, "MATCH") && !eq(state, "DIFFERS"))) {
            continue;
        }
        for (int i = 0; i < n_funcs; i++) {
            if (eq(funcs[i]->name, name) && eq(files[funcs[i]->file].name, file)) {
                int b = 0;
                while ((int) funcs[i]->size >= band[b]) {
                    b++;
                }
                if (eq(state, "MATCH")) {
                    good[b]++;
                    bytes += funcs[i]->size;
                } else if (of == (int) funcs[i]->size / 4) {
                    same_size[b]++;
                }
            }
        }
    }
    for (int i = 0; i < n_funcs; i++) {
        int b = 0;
        while ((int) funcs[i]->size >= band[b]) {
            b++;
        }
        count_[b]++;
        all_bytes += funcs[i]->size;
    }
    printf("size          functions  match          same length only\n");
    for (int b = 0; b < 8; b++) {
        printf("%5d-%-6s %9d %6d  %3d%% %10d\n", b ? band[b - 1] : 0, b < 7 ? fmt("%d", band[b] - 1) : "", count_[b], good[b], count_[b] ? 100 * good[b] / count_[b] : 0, same_size[b]);
        n += count_[b];
        m_ += good[b];
    }
    printf("%d of %d functions match untouched (%d of %d bytes, %.1f%%); %d left out because they don't compile; %d DECLARE lines\n", m_, n, bytes, all_bytes, 100.0 * bytes / all_bytes, n_skip, declare_lines);
}

static void make_folders(char *path)
{
    for (char *p = path + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            mkdir(path, 0777);
            *p = '/';
        }
    }
}

int main(int argc, char **argv)
{
    const char *path = NULL, *dir = NULL, *library = "include/library.h";
    const char *want[256];
    int n = 0;

    if (getenv("HH_GAME") && *getenv("HH_GAME")) {
        char *top = realpath("/proc/self/exe", NULL), *cut = top ? strstr(top, "/build/bin/") : NULL;
        if (cut) {
            *cut = 0;
        }
        const char *folder = fmt("%s/games/%s", cut ? top : ".", getenv("HH_GAME"));
        if (chdir(folder)) {
            die("there is no %s", folder);
        }
    }
    {
        char *t = (char *) read_file("config/game.json", NULL), *p = t ? strstr(t, "\"exe\"") : NULL, *end = NULL;
        if (p && (p = strchr(p + 5, '"')) && (end = strchr(p + 1, '"'))) {
            *end = 0;
            path = fmt("orig/%s", p + 1);
        }
    }
    {
        char *t = (char *) read_file("config/toolchain.json", NULL);
        old_compiler = t && strstr(t, "gcc2.9-");
        cut_floats = t && strstr(t, "2.96") && !strstr(t, "\"nearest\"");
    }
    for (int i = 1; i < argc; i++) {
        if (eq(argv[i], "-o") && i + 1 < argc) {
            dir = argv[++i];
        } else if (eq(argv[i], "-exe") && i + 1 < argc) {
            path = argv[++i];
        } else if (eq(argv[i], "-library") && i + 1 < argc) {
            library = argv[++i];
        } else if (eq(argv[i], "-report") && i + 1 < argc) {
            load_exe(path);
            read_debug();
            report(argv[++i]);
            return 0;
        } else if (eq(argv[i], "-skip") && i + 1 < argc) {
            char *t = (char *) read_file(argv[++i], NULL);
            for (char *w = t ? strtok(t, "\r\n") : NULL; w; w = strtok(NULL, "\r\n")) {
                GROW(skipped, n_skipped, c_skipped);
                skipped[n_skipped++] = w;
            }
        } else if (eq(argv[i], "-done") && i + 1 < argc) {
            done = argv[++i];
        } else if (eq(argv[i], "-built") && i + 1 < argc) {
            built = argv[++i];
        } else if (n < 256) {
            want[n++] = argv[i];
        }
    }
    if (!path) {
        die("config/game.json names no executable");
    }
    if (!n) {
        die("usage: draft NAME... | FILE.c... | all -o DIR [-skip FILE] [-exe FILE] [-built DIR]");
    }
    load_exe(path);
    read_debug();
    index_debug();
    find_varargs();
    find_variants();
    read_library(library);
    index_debug();
    {
        char *a = (char *) read_file("include/functions.h", NULL);
        headers = fmt(" %s", a ? a : "");
    }
    if (dir) {
        char *p = fmt("%s/", dir);
        make_folders(p);
        map = fopen(fmt("%s/../map.txt", dir), "w");
        notes_out = fopen(fmt("%s/../problems.txt", dir), "w");
        tight_out = fopen(fmt("%s/../tight.txt", dir), "w");
    }
    for (int i = 0; i < n; i++) {
        bool found = false;
        for (int k = 0; k < n_files; k++) {
            if (!eq(want[i], "all") && !eq(want[i], files[k].name)) {
                continue;
            }
            found = true;
            dest = stdout;
            if (!read_finished(&files[k])) {
                continue;
            }
            if (dir) {
                char *p = fmt("%s/%s", dir, files[k].name);
                make_folders(p);
                dest = fopen(p, "w");
                if (!dest) {
                    die("cannot write %s", p);
                }
            }
            write_file(&files[k]);
            if (dir) {
                fclose(dest);
            }
        }
        for (int k = 0; k < n_funcs && !found; k++) {
            if (eq(funcs[k]->name, want[i])) {
                found = true;
                dest = stdout;
                find_undeclared(&files[funcs[k]->file]);
                write_function(funcs[k]);
                total++;
                clean += !problems;
                total_problems += problems;
                if (problems) {
                    fprintf(stderr, "%s: %d not expressed: %s\n", funcs[k]->name, problems, problem_text);
                }
            }
        }
        if (!found) {
            fprintf(stderr, "%s: not one of the game's functions or files\n", want[i]);
        }
    }
    fprintf(stderr, "%d functions, %d with nothing left out, %d things not expressed", total, clean, total_problems);
    fprintf(stderr, "; %d constants that the compiler folded from others\n", folded);
    return 0;
}
