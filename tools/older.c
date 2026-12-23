// older.c -- a function here and in an older release of the same source, line by line
//
//   older NAME...           what stands on the lines of an older release that this one has no code for, and where the
//                           two differ
//   older -a NAME...        every line, also those that are the same
//   older FILE.c ...        one line for each function of these files that differs, and the sums. With the folder: game/game_anm.c
//   older all               the sums for every file
//   older check             does 2001 have every test of config/older-tests.csv, on its line, and this release none there?
//
// Options: -r N takes the Nth release of the list (default 1: December 2001). NAME=OTHER when it has another name there.
// tools/near-older.conf lists the releases, or the file HH_SIBLINGS names. docs/older-releases.md says what they show.
//
// Both numbers are the original's source lines. In brackets: the line has no record in this release, and the number
// follows from the lines around it. `?`: the lines around it have moved apart, so its place isn't known.
//
// The older compiler is another one, so this compares what a line does: its calls, variables, members, constants and
// strings, and how many tests it has. The order of the operands, how often each is read and the way a jump goes are left
// out, and so are the sizes of array elements, which only the older compiler multiplies by.
//
// "jumps": both do the same, but 2001 has more plain jumps there. Its compiler writes one for every `break;` and over every
// else, also behind a `return;`, on the line of the `} else`. Ours leaves out those that nothing reaches or that change
// nothing. So such a line says something about the structure: is there an else, a `default: break;`, a last `break;`?

#include "near_game.h"
#include <iconv.h>

typedef struct {
    int line, from, to;                                      // instructions [from, to)
    const char **word;                                       // what it names, sorted, each once
    int nword;
    int unknown;                                             // members of a pointer whose type isn't known: they fit any word
    int tests, jumps;                                        // conditional branches; other jumps
    int mate;                                                // the segment of the other release, or -1
} Seg;

typedef struct {
    const Game *g;
    Func *f;
    Seg *seg;
    int n, first, last;                                      // its first and last line
} Side;

typedef struct {
    int same, only_here, only_there, differ, jumps, moved;   // jumps: lines there with nothing but a jump; moved: lines that
} Sum;                                                       // agree, but 2001 has more plain jumps there

static int show_all;

static int cmp_word(const void *a, const void *b)
{
    return strcmp(*(const char *const *) a, *(const char *const *) b);
}

static int is_test(uint32_t w)
{
    return any_branch(w) && w >> 16 != 0x1000;                // 0x1000: beq zero,zero, a plain jump
}

static int line_of(const DebugFunc *d, uint32_t addr)
{
    int line = 0;
    for (int i = 0; i < d->nline && d->line[i].addr <= addr; i++) {
        line = d->line[i].line;
    }
    return line;
}

static int names_something(const Ins *x)
{
    return x->text && !x->frame && x->kind != O_FRAME && x->kind != O_PAIR && x->kind != O_BRANCH && x->kind != O_NONE && x->kind != O_TABLE;
}

static int is_element_size(const Func *f, int k)             // a number that only a multiplication uses
{
    if (f->ins[k].kind != O_NUMBER) {
        return 0;
    }
    uint32_t reg = f->ins[k].word >> 16 & 31;
    for (int i = k + 1; i < f->n && i < k + 4; i++) {
        uint32_t w = f->ins[i].word, op = w >> 26, fn = w & 63;
        if (((op == 0 && (fn == 24 || fn == 25)) || (op == 28 && fn < 2)) && ((w >> 21 & 31) == reg || (w >> 16 & 31) == reg)) {
            return 1;
        }
    }
    return 0;
}

static Side open_side(const Game *g, Func *f)
{
    Side s = {g, f, NULL, 0, 0, 0};
    const DebugFunc *d = f->debug;
    if (!f->ins) {
        analyse(g, f);
    }
    for (int i = 0; i < d->nline; i++) {
        int from = (int) (d->line[i].addr - f->addr) / 4, to = i + 1 < d->nline ? (int) (d->line[i + 1].addr - f->addr) / 4 : f->n;
        s.first = !i || d->line[i].line < s.first ? d->line[i].line : s.first;
        s.last = d->line[i].line > s.last ? d->line[i].line : s.last;
        if (from >= to || from >= f->n) {
            continue;
        }
        if (s.n && s.seg[s.n - 1].line == d->line[i].line) {
            s.seg[s.n - 1].to = to;
            continue;
        }
        GROW(s.seg, s.n);
        s.seg[s.n++] = (Seg) {.line = d->line[i].line, .from = from, .to = to, .mate = -1};
    }
    for (int i = 0; i < s.n; i++) {
        Seg *q = &s.seg[i];
        for (int k = q->from; k < q->to && k < f->n; k++) {
            const Ins *x = &f->ins[k];
            q->tests += is_test(x->word);
            q->jumps += any_branch(x->word) && !is_test(x->word);
            if (x->kind == O_OFFSET) {
                q->unknown++;
            } else if (names_something(x) && !is_element_size(f, k)) {
                GROW(q->word, q->nword);
                q->word[q->nword++] = is_store((int) (x->word >> 26)) ? keepf("%s =", x->text) : x->text;
            }
        }
        if (q->nword) {
            int n = 0;
            qsort(q->word, (size_t) q->nword, sizeof *q->word, cmp_word);
            for (int k = 0; k < q->nword; k++) {
                if (!n || strcmp(q->word[n - 1], q->word[k])) {
                    q->word[n++] = q->word[k];
                }
            }
            q->nword = n;
        }
    }
    return s;
}

static int shared(const Seg *a, const Seg *b)                // how many words they have in common
{
    int i = 0, k = 0, n = 0;
    while (i < a->nword && k < b->nword) {
        int c = strcmp(a->word[i], b->word[k]);
        n += !c;
        i += c <= 0;
        k += c >= 0;
    }
    return n;
}

static int is_same(const Seg *a, const Seg *b)
{
    int n = shared(a, b);
    return a->nword - n <= b->unknown && b->nword - n <= a->unknown && a->tests == b->tests;
}

// How well two segments go together, 0 to 100. Lines at the same distance from an end of the function go together more.
static int likeness(const Side *a, int i, const Side *b, int k)
{
    const Seg *x = &a->seg[i], *y = &b->seg[k];
    int words = x->nword + y->nword, alike = words ? 160 * shared(x, y) / words : x->tests == y->tests && x->jumps == y->jumps ? 40 : 0;
    int from_first = x->line - a->first == y->line - b->first, from_last = a->last - x->line == b->last - y->line;
    if (!alike && !(from_first && from_last)) {
        return 0;
    }
    return alike / 2 + 12 * from_first + 8 * from_last;
}

// Pair the segments, in order, so that the sum of their likeness is the greatest.
static void pair_up(Side *a, Side *b)
{
    int w = b->n + 1;
    int *best = xalloc((size_t) (a->n + 1) * (size_t) w * sizeof *best);
    for (int i = a->n - 1; i >= 0; i--) {
        for (int k = b->n - 1; k >= 0; k--) {
            int skip = best[(i + 1) * w + k] > best[i * w + k + 1] ? best[(i + 1) * w + k] : best[i * w + k + 1], like = likeness(a, i, b, k);
            int both = like > 20 ? like + best[(i + 1) * w + k + 1] : 0;
            best[i * w + k] = both > skip ? both : skip;
        }
    }
    for (int i = 0, k = 0; i < a->n && k < b->n;) {
        int like = likeness(a, i, b, k);
        if (like > 20 && best[i * w + k] == like + best[(i + 1) * w + k + 1]) {
            a->seg[i].mate = k;
            b->seg[k].mate = i;
            i++;
            k++;
        } else if (best[i * w + k] == best[(i + 1) * w + k]) {
            i++;
        } else {
            k++;
        }
    }
    free(best);
}

// The line of the other release that stands where this one's segment is, or 0 when the lines around it have moved apart.
static int place_of(const Side *s, int i, const Side *other)
{
    int line = s->seg[i].line, before = s->first, before2 = other->first, after = s->last, after2 = other->last;
    for (int k = 0; k < s->n; k++) {
        if (s->seg[k].mate >= 0) {
            int here = s->seg[k].line, there = other->seg[s->seg[k].mate].line;
            if (here <= line && here >= before) {
                before = here;
                before2 = there;
            }
            if (here >= line && here <= after) {
                after = here;
                after2 = there;
            }
        }
    }
    return after - before == after2 - before2 ? before2 + line - before : 0;
}

// A string that near_game.h has written with \x escapes, with its Japanese text readable.
static const char *readable(const char *s)
{
    static char in[1200], out[2400];
    static iconv_t to = (iconv_t) -1;
    size_t n = 0, left = sizeof out - 1;
    char *from = in, *at = out;
    for (; *s && n < sizeof in - 1; s++) {
        unsigned byte;
        if (s[0] == '\\' && s[1] == 'x' && sscanf(s + 2, "%2x", &byte) == 1) {
            in[n++] = (char) byte;
            s += 3;
        } else {
            in[n++] = *s;
        }
    }
    in[n] = 0;
    if (to == (iconv_t) -1 && (to = iconv_open("UTF-8", "CP932")) == (iconv_t) -1) {
        return in;
    }
    iconv(to, NULL, NULL, NULL, NULL);
    if (iconv(to, &from, &n, &at, &left) == (size_t) -1 && n > 3) {
        return in;                                           // not Japanese text; a cut-off last character is all right
    }
    strcpy(at, n ? "\"" : "");
    return out;
}

// What a segment does, in the order of its instructions.
static void print_code(const Side *s, const Seg *q)
{
    const char *gap = "";
    for (int k = q->from; k < q->to && k < s->f->n; k++) {
        const Ins *x = &s->f->ins[k];
        if (x->kind == O_CALL) {
            printf("%s%s()", gap, x->text);
        } else if (x->kind == O_BRANCH) {
            int to = line_of(s->f->debug, s->f->addr + 4 * (uint32_t) x->value);
            printf("%s%s %s%d", gap, is_test(x->word) ? "test" : "jump", x->value == k + 2 ? "to the next instruction, " : "to ", to);
        } else if (names_something(x)) {
            printf("%s%s%s", gap, x->kind == O_STRING ? readable(x->text) : x->text, is_store((int) (x->word >> 26)) ? " =" : "");
        } else {
            continue;
        }
        gap = " | ";
    }
    printf("%s\n", *gap ? "" : "(nothing with a name)");
}

static void print_numbers(int here, int is_free, int there)
{
    char a[24] = "", b[24] = "";
    if (here) {
        snprintf(a, sizeof a, is_free ? "[%d]" : "%d ", here);
    } else {
        snprintf(a, sizeof a, "? ");
    }
    if (there) {
        snprintf(b, sizeof b, "%d", there);
    }
    printf("  %7s %6s  ", a, b);
}

static Sum compare_sides(Side *a, Side *b, int print)
{
    Sum sum = {0};
    pair_up(a, b);
    for (int i = 0, k = 0; i < a->n || k < b->n;) {
        if (k < b->n && b->seg[k].mate < 0) {                // only there
            const Seg *q = &b->seg[k];
            int only_jump = !q->nword && !q->tests && q->jumps;
            sum.only_there += !only_jump;
            sum.jumps += only_jump;
            if (print) {
                print_numbers(place_of(b, k, a), 1, q->line);
                printf("only there: ");
                print_code(b, q);
            }
            k++;
        } else if (i < a->n && a->seg[i].mate < 0) {
            sum.only_here++;
            if (print) {
                print_numbers(a->seg[i].line, 0, 0);
                printf("only here:  ");
                print_code(a, &a->seg[i]);
            }
            i++;
        } else {
            const Seg *x = &a->seg[i], *y = &b->seg[k];
            int same = is_same(x, y);
            int moved = same && y->jumps > x->jumps;             // ours has more after a float test: that is the compiler
            sum.same += same && !moved;
            sum.moved += moved;
            sum.differ += !same;
            if (print && (!same || moved)) {
                print_numbers(x->line, 0, y->line);
                printf(moved ? "jumps:      " : "here:       ");
                print_code(a, x);
                printf("%17s there:      ", "");
                print_code(b, y);
            } else if (print && show_all) {
                print_numbers(x->line, 0, y->line);
                printf("same:       ");
                print_code(a, x);
                printf("%17s there:      ", "");
                print_code(b, y);
            }
            i++;
            k++;
        }
    }
    return sum;
}

static int has_local(const DebugFunc *d, const char *name)
{
    for (int i = 0; i < d->nparam + d->nlocal; i++) {
        if (!strcmp(i < d->nparam ? d->param[i].name : d->local[i - d->nparam].name, name)) {
            return 1;
        }
    }
    return 0;
}

static void print_only(const DebugFunc *d, const DebugFunc *other, const char *where)
{
    int n = 0;
    for (int i = 0; i < d->nparam + d->nlocal; i++) {
        const Local *l = i < d->nparam ? &d->param[i] : &d->local[i - d->nparam];
        if (!has_local(other, l->name)) {
            char s[300];
            declare(s, sizeof s, l->type, l->name);
            printf("%s%s", n++ ? ", " : keepf("  locals only %s: ", where), s);
        }
    }
    if (n) {
        printf("\n");
    }
}

static void print_sum(const Sum *s)
{
    printf("%d the same, %d only there", s->same, s->only_there);
    if (s->jumps) {
        printf(" (and %d with only a jump)", s->jumps);
    }
    printf(", %d only here, %d differ, %d with more jumps", s->only_here, s->differ, s->moved);
}

static int older_one(const Game *here, const Game *there, const char *word)
{
    const char *eq = strchr(word, '='), *other = eq ? eq + 1 : word;
    char *name = keep(word);
    if (eq) {
        name[eq - word] = 0;
    }
    Func *f = find(here, name, NULL), *o = f ? find(there, other, f->file) : NULL;
    if (!f || !f->debug) {
        printf("%s: not one of the game's functions\n", name);
        return 1;
    }
    if (!o || !o->debug) {
        printf("%s: %s doesn't have it\n", name, there->title);
        return 0;
    }
    Side a = open_side(here, f), b = open_side(there, o);
    printf("%s  %s: lines %d to %d here, %d to %d in %s\n", f->file, f->name, a.first, a.last, b.first, b.last, there->title);
    print_only(f->debug, o->debug, "here");
    print_only(o->debug, f->debug, "there");
    Sum sum = compare_sides(&a, &b, 1);
    printf("  ");
    print_sum(&sum);
    printf("\n");
    return 0;
}

static void older_file(const Game *here, const Game *there, const char *file, int details)
{
    int functions = 0, missing = 0, same = 0;
    Sum all = {0};
    for (int i = 0; i < here->nfunc; i++) {
        Func *f = &here->func[i], *o;
        if (strcmp(f->file, file)) {
            continue;
        }
        functions++;
        o = find(there, f->name, f->file);
        if (!o || !o->debug || !f->debug) {
            missing++;
            if (details) {
                printf("  %-32s not there\n", f->name);
            }
            continue;
        }
        Side a = open_side(here, f), b = open_side(there, o);
        Sum s = compare_sides(&a, &b, 0);
        int moved = (a.last - a.first) - (b.last - b.first);
        all = (Sum) {all.same + s.same, all.only_here + s.only_here, all.only_there + s.only_there, all.differ + s.differ, all.jumps + s.jumps, all.moved + s.moved};
        if (!moved && !s.only_here && !s.only_there && !s.differ && !s.jumps && !s.moved) {
            same++;
        } else if (details) {
            printf("  %-32s ", f->name);
            print_sum(&s);
            if (moved) {
                printf("; %d line%s %s here", abs(moved), abs(moved) == 1 ? "" : "s", moved > 0 ? "more" : "fewer");
            }
            printf("\n");
        }
    }
    if (!functions) {
        printf("%s: no function of the game is in a file of this name (give it with its folder: game/game_anm.c)\n", file);
        return;
    }
    printf("%-22s %3d functions, %3d the same, %3d not there; lines: ", file, functions, same, missing);
    print_sum(&all);
    printf("\n");
}

// Each place that rules accepts because of the older release. There must be a test on that line there and none here. When both
// have the test, the arm under it was empty if the next code is a jump over the else, on a later line: a `return;` or
// `break;` in the braces has a line of its own, and `if (!(...))` has no jump. For an else and a return the jump is enough.
static int check(const Game *here, const Game *there)
{
    char *text = read_file(hh_path("config/older-tests.csv"), NULL), *field[5];
    int n = 0, bad = 0;
    if (!text || !csv_next(&text, field, 5)) {
        die("can't read config/older-tests.csv");
    }
    while (csv_next(&text, field, 5) == 5) {
        Func *f = find(here, field[0], NULL), *o = find(there, strcmp(field[0], "Mem_DispInfo") ? field[0] : "MEM_DispInfo", NULL);
        int line = atoi(field[3]), found = 0;
        const char *trouble = "2001 has no such line";
        n++;
        if (!f || !f->debug || !o || !o->debug) {
            printf("%s: not in both releases\n", field[0]);
            bad++;
            continue;
        }
        Side a = open_side(here, f), b = open_side(there, o);
        pair_up(&a, &b);
        for (int i = 0; i < b.n; i++) {
            const Seg *q = &b.seg[i], *mate = q->mate >= 0 ? &a.seg[q->mate] : NULL;
            if (q->line == line && !found) {
                int is_if = !strcmp(field[1], "if");
                int over_else = q->jumps || (i + 1 < b.n && b.seg[i + 1].line > line && !is_test(o->ins[b.seg[i + 1].from].word) && any_branch(o->ins[b.seg[i + 1].from].word));
                trouble = is_if && !q->tests ? "2001 has no test there" : !is_if && !q->jumps ? "2001 has no jump there"
                    : is_if && mate && mate->tests >= q->tests && !over_else ? "this release shows as much, and 2001 has no jump over an else" : NULL;
                found = !trouble;
                printf("%-26s %-6s %-52s %5d  ", field[0], field[1], field[2], line);
                print_code(&b, q);
            }
        }
        if (!found) {
            bad++;
            printf("%s, %s (%s), line %d: %s\n", field[0], field[1], field[2], line, trouble);
        }
    }
    printf("%d places on the list, %d not confirmed\n", n, bad);
    return bad != 0 || !n;
}

int main(int argc, char **argv)
{
    static Game game;
    const char **word = xalloc((size_t) argc * sizeof *word);
    int nword = 0, status = 0, which = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-a")) {
            show_all = 1;
        } else if (!strcmp(argv[i], "-r") && i + 1 < argc) {
            which = atoi(argv[++i]);
        } else {
            word[nword++] = argv[i];
        }
    }
    if (!nword || word[0][0] == '-') {
        printf("older [-a] [-r N] NAME... | older [-r N] FILE.c... | older [-r N] all | older check\n");
        return 2;
    }
    if (!load_game(&game, game_setting("name"), game_exe(), 0)) {
        die("%s", elf_error[0] ? elf_error : "the executable has no debug info");
    }
    load_siblings("tools/near-older.conf");
    if (which < 1 || which > nsibling) {
        die("there are %d older releases: see tools/near-older.conf", nsibling);
    }
    const Game *there = &sibling[which - 1];
    if (!strcmp(word[0], "check")) {
        return check(&game, there);
    }
    for (int i = 0; i < nword; i++) {
        size_t n = strlen(word[i]);
        if (!strcmp(word[i], "all")) {
            for (int k = 0; k < game.nfunc; k++) {
                if (!k || strcmp(game.func[k].file, game.func[k - 1].file)) {
                    older_file(&game, there, game.func[k].file, 0);
                }
            }
        } else if (n > 2 && !strcmp(word[i] + n - 2, ".c")) {
            older_file(&game, there, word[i], 1);
        } else {
            if (i) {
                printf("\n");
            }
            status |= older_one(&game, there, word[i]);
        }
    }
    return status;
}
