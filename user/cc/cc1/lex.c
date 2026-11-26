/*
SurfOS C toolchain: cc1's lexer
----------------------
File: lex.c     Date: 11/22/26
----------------------
Preprocessed text into tokens. The text is what cpp writes: no directives but the markers
"# 12 "file.c"" (and "#line 12 "file.c""), which say where the next line came from, and #pragma
lines passed through. Comments are skipped all the same, so a file that was never preprocessed
still reads.

Once the run is stopped (cc1.c) every token is the end of the file.
*/

#include "cc1.h"

void c1_lex_init(struct cc *c, const char *text, size_t len) {
    c->p = text;
    c->end = text + len;
    c->line = 1;
    c->at_bol = 1;
    c->has_ahead = 0;
}

static int at(struct cc *c, size_t k) {
    return (size_t)(c->end - c->p) > k ? (unsigned char)c->p[k] : -1;
}

static int is_alpha(int ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static int is_digit(int ch) {
    return ch >= '0' && ch <= '9';
}

static int hexval(int ch) {
    if(ch >= '0' && ch <= '9') return ch - '0';
    if(ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if(ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

static void error_here(struct cc *c, const char *what) {
    c->tok.line = c->line;
    c->tok.file = c->file;
    c1_error(c, "%s", what);
}

static const char *file_name(struct cc *c, const char *s, int len) {
    struct filename *f;

    for(f = c->files; f; f = f->next)
        if((int)strlen(f->name) == len && !memcmp(f->name, s, (size_t)len)) return f->name;
    f = c1_alloc(c, sizeof(*f));
    f->name = c1_alloc(c, (size_t)len + 1);
    memcpy(f->name, s, (size_t)len);
    f->next = c->files;
    c->files = f;
    return f->name;
}

/* A line that starts with #: a marker, or a pragma. p is at the #; the line's end is left unread. */
static void directive(struct cc *c) {
    const char *s = c->p + 1, *e = s, *w;
    int n = 0, digits = 0;

    while(e < c->end && *e != '\n') e++;
    while(s < e && (*s == ' ' || *s == '\t')) s++;
    w = s;
    while(s < e && is_alpha((unsigned char)*s)) s++;
    if(s - w == 6 && !memcmp(w, "pragma", 6)) {
        while(s < e && (*s == ' ' || *s == '\t')) s++;
        if(e - s >= 4 && !memcmp(s, "pack", 4)) error_here(c, "#pragma pack is not supported");
        else if(c->opts && c->opts->warn_all) {
            c->tok.line = c->line;
            c->tok.file = c->file;
            c1_warn(c, "a #pragma that is not known is ignored");
        }
        c->p = e;
        return;
    }
    if(s != w && !(s - w == 4 && !memcmp(w, "line", 4))) {
        error_here(c, "a preprocessing directive in preprocessed text");
        c->p = e;
        return;
    }
    while(s < e && (*s == ' ' || *s == '\t')) s++;
    for(; s < e && is_digit((unsigned char)*s); s++, digits++)
        if(n < 100000000) n = n * 10 + (*s - '0');
    if(!digits) {
        error_here(c, "a stray '#'");
        c->p = e;
        return;
    }
    while(s < e && (*s == ' ' || *s == '\t')) s++;
    if(s < e && *s == '"') {
        char name[512];
        int len = 0;

        for(s++; s < e && *s != '"'; s++) {
            if(*s == '\\' && s + 1 < e) s++;
            if(len < (int)sizeof(name) - 1) name[len++] = *s;
        }
        c->file = file_name(c, name, len);
    }
    c->line = n - 1;                            /* the newline that ends this line makes it n */
    c->p = e;
}

static void skip_space(struct cc *c) {
    for(;;) {
        int ch = at(c, 0);

        if(ch == '\n') {
            c->line++;
            c->at_bol = 1;
            c->p++;
        }
        else if(ch == ' ' || ch == '\t' || ch == '\r' || ch == '\f' || ch == '\v') c->p++;
        else if(ch == '/' && at(c, 1) == '*') {
            c->p += 2;
            while(c->p < c->end && !(c->p[0] == '*' && at(c, 1) == '/')) {
                if(*c->p == '\n') c->line++;
                c->p++;
            }
            if(c->p >= c->end) error_here(c, "a comment that does not end");
            else c->p += 2;
        }
        else if(ch == '/' && at(c, 1) == '/') {
            while(c->p < c->end && *c->p != '\n') c->p++;
        }
        else if(ch == '#' && c->at_bol) directive(c);
        else return;
    }
}

/* An escape sequence after its backslash; p is past it afterwards. *wide is set for \u and \U,
   whose value is a code point. */
static unsigned escape(struct cc *c, int *wide) {
    int ch = at(c, 0), i, n, d;
    unsigned v = 0;

    *wide = 0;
    if(ch < 0) return 0;
    c->p++;
    switch(ch) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'r': return '\r';
    case 'a': return 7;
    case 'b': return 8;
    case 'f': return 12;
    case 'v': return 11;
    case 'e': return 27;                        /* GCC's, and SurfOS's sources use it */
    case '\\': case '\'': case '"': case '?': return (unsigned)ch;
    case 'x':
        for(n = 0; (d = hexval(at(c, 0))) >= 0; n++, c->p++) {
            if(v > 0xfffffff) { error_here(c, "a hex escape too large"); v = 0; }
            v = v * 16 + (unsigned)d;
        }
        if(!n) error_here(c, "\\x with no hex digits");
        return v;
    case 'u': case 'U':
        n = ch == 'u' ? 4 : 8;
        for(i = 0; i < n && (d = hexval(at(c, 0))) >= 0; i++, c->p++) v = v * 16 + (unsigned)d;
        if(i != n) error_here(c, "a universal character name cut short");
        *wide = 1;
        return v;
    default:
        if(ch >= '0' && ch <= '7') {
            v = (unsigned)(ch - '0');
            for(i = 0; i < 2 && at(c, 0) >= '0' && at(c, 0) <= '7'; i++, c->p++) v = v * 8 + (unsigned)(at(c, 0) - '0');
            return v;
        }
        error_here(c, "an escape sequence that is not known");
        return (unsigned)ch;
    }
}

static void put_utf8(struct tc_buf *b, unsigned v) {
    if(v < 0x80) tc_buf_putc(b, (int)v);
    else if(v < 0x800) {
        tc_buf_putc(b, (int)(0xc0 | (v >> 6)));
        tc_buf_putc(b, (int)(0x80 | (v & 0x3f)));
    }
    else if(v < 0x10000) {
        tc_buf_putc(b, (int)(0xe0 | (v >> 12)));
        tc_buf_putc(b, (int)(0x80 | ((v >> 6) & 0x3f)));
        tc_buf_putc(b, (int)(0x80 | (v & 0x3f)));
    }
    else {
        tc_buf_putc(b, (int)(0xf0 | ((v >> 18) & 7)));
        tc_buf_putc(b, (int)(0x80 | ((v >> 12) & 0x3f)));
        tc_buf_putc(b, (int)(0x80 | ((v >> 6) & 0x3f)));
        tc_buf_putc(b, (int)(0x80 | (v & 0x3f)));
    }
}

static void lex_string(struct cc *c, struct tok *t) {
    struct tc_buf b;
    int wide;

    tc_buf_init(&b);
    c->p++;
    for(;;) {
        int ch = at(c, 0);

        if(ch < 0 || ch == '\n') {
            error_here(c, "a string that does not end on its line");
            break;
        }
        c->p++;
        if(ch == '"') break;
        if(ch == '\\') {
            unsigned v = escape(c, &wide);

            if(wide) put_utf8(&b, v);
            else {
                if(v > 255) error_here(c, "an escape that does not fit a char");
                tc_buf_putc(&b, (int)(v & 0xff));
            }
        }
        else tc_buf_putc(&b, ch);
    }
    t->kind = T_STR;
    t->len = 0;
    t->str = NULL;
    if(b.failed || b.len > MAX_OBJECT - 1) {
        if(b.len > MAX_OBJECT - 1) error_here(c, "a string too long");
        else c1_out_of_memory(c);
    }
    else {
        t->str = c1_big(c, b.len + 1);
        if(t->str) {
            if(b.len) memcpy(t->str, b.p, b.len);
            t->len = (int)b.len;
        }
    }
    if(!t->str) t->str = c1_talloc(c, 1);
    tc_buf_free(&b);
}

static void lex_char(struct cc *c, struct tok *t, int is_wide) {
    unsigned v = 0;
    int n = 0, wide;

    c->p++;
    for(;;) {
        int ch = at(c, 0);
        unsigned one;

        if(ch < 0 || ch == '\n') {
            error_here(c, "a character constant that does not end");
            break;
        }
        c->p++;
        if(ch == '\'') break;
        if(ch == '\\') {
            one = escape(c, &wide);
            if(!is_wide && !wide && one > 255) error_here(c, "an escape that does not fit a char");
        }
        else one = (unsigned)ch;
        v = is_wide ? one : ((v << 8) | (one & 0xff)) & 0xffffffffu;
        n++;
    }
    if(!n) error_here(c, "an empty character constant");
    t->kind = T_INT;
    t->ty = c->basic[is_wide ? TY_LONG : TY_INT];
    if(n == 1 && !is_wide) t->ival = (v & 0x80) ? (i64)v - 256 : (i64)v;       /* char is signed */
    else t->ival = (v & 0x80000000u) ? (i64)v - ((i64)1 << 32) : (i64)v;
    if(n > 1 && !is_wide) {
        t->line = c->line;
        c1_warn(c, "a character constant of several characters");
    }
}

static void lex_number(struct cc *c, struct tok *t) {
    char buf[MAX_NUMBER + 1];
    int len = 0, i, is_hex, is_float = 0, base, digits_end, u = 0, l = 0, overflow = 0, last = 0;
    u64 v = 0;

    /* a sign belongs to the number only right after an exponent's letter */
    for(;;) {
        int ch = at(c, 0);

        if(!(is_alpha(ch) || is_digit(ch) || ch == '.'
             || ((ch == '+' || ch == '-') && (last == 'e' || last == 'E' || last == 'p' || last == 'P')))) break;
        if(len < MAX_NUMBER) buf[len] = (char)ch;
        len++;
        last = ch;
        c->p++;
    }
    if(len > MAX_NUMBER) {
        error_here(c, "a number too long");
        len = 1;
        buf[0] = '0';
    }
    buf[len] = 0;
    is_hex = len > 1 && buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X');
    for(i = 0; i < len; i++) {
        if(buf[i] == '.') is_float = 1;
        if(is_hex ? (buf[i] == 'p' || buf[i] == 'P') : (buf[i] == 'e' || buf[i] == 'E')) is_float = 1;
    }
    if(is_float) {
        int kind = TY_DOUBLE;

        /* its type by its suffix, its value in the x87's precision: a constant is worked out as every other
           floating value is (FLT_EVAL_METHOD 2) and rounded to its type where a value is: expr.c */
        last = buf[len - 1];
        if(last == 'f' || last == 'F') { kind = TY_FLOAT; len--; }
        else if(last == 'l' || last == 'L') { kind = TY_LDOUBLE; len--; }
        t->kind = T_FLOAT;
        t->ty = c->basic[kind];
        if(c1_fp_parse(buf, len, PREC_LDOUBLE, &t->fval)) {
            error_here(c, "a floating constant that is malformed");
            memset(&t->fval, 0, sizeof(t->fval));
        }
        return;
    }
    base = is_hex ? 16 : buf[0] == '0' ? 8 : 10;
    for(i = is_hex ? 2 : 0; i < len; i++) {
        int d = hexval((unsigned char)buf[i]);

        if(d < 0 || d >= base) break;
        if(v > (~(u64)0 - (u64)d) / (u64)base) overflow = 1;
        v = v * (u64)base + (u64)d;
    }
    digits_end = i;
    if(is_hex && digits_end == 2) error_here(c, "a hex constant with no digits");
    for(; i < len; i++) {
        if((buf[i] == 'u' || buf[i] == 'U') && !u) u = 1;
        else if((buf[i] == 'l' || buf[i] == 'L') && !l) {
            l = 1;
            if(i + 1 < len && buf[i + 1] == buf[i]) { l = 2; i++; }
        }
        else {
            error_here(c, base == 8 && is_digit((unsigned char)buf[i]) ? "a digit that is not octal"
                                                                         : "a suffix on a number that is not known");
            break;
        }
    }
    if(overflow) error_here(c, "an integer constant too large for any type");
    t->kind = T_INT;
    t->ival = (i64)v;
    /* the first type of the standard's list that holds it; int and long are both 32 bits */
    if(l < 2 && v <= 0x7fffffffu && !u) t->ty = c->basic[l ? TY_LONG : TY_INT];
    else if(l < 2 && v <= 0xffffffffu && (u || base != 10)) t->ty = c->basic[l ? TY_ULONG : TY_UINT];
    else if(!u && v <= (~(u64)0 >> 1)) t->ty = c->basic[TY_LLONG];
    else {
        if(!u && base == 10) {
            t->line = c->line;
            c1_warn(c, "an integer constant so large that it is unsigned");
        }
        t->ty = c->basic[TY_ULLONG];
    }
}

static const struct {
    const char *text;
    int kind;
} puncts[] = {
    { "...", T_ELLIPSIS }, { "<<=", T_SHLEQ }, { ">>=", T_SHREQ },
    { "->", T_ARROW }, { "++", T_INC }, { "--", T_DEC }, { "<<", T_SHL }, { ">>", T_SHR }, { "<=", T_LE },
    { ">=", T_GE }, { "==", T_EQ }, { "!=", T_NE }, { "&&", T_LAND }, { "||", T_LOR }, { "+=", T_ADDEQ },
    { "-=", T_SUBEQ }, { "*=", T_MULEQ }, { "/=", T_DIVEQ }, { "%=", T_MODEQ }, { "&=", T_ANDEQ },
    { "|=", T_OREQ }, { "^=", T_XOREQ }, { "<:", '[' }, { ":>", ']' }, { "<%", '{' }, { "%>", '}' }
};

static void lex(struct cc *c, struct tok *t) {
    int ch;
    size_t i;

    t->id = NULL;
    t->ty = NULL;
    t->str = NULL;
    t->len = 0;
    t->ival = 0;
again:
    if(c->stop) {
        t->kind = T_EOF;
        return;
    }
    skip_space(c);
    t->line = c->line;
    t->file = c->file;
    c->at_bol = 0;
    ch = at(c, 0);
    if(ch < 0) {
        t->kind = T_EOF;
        return;
    }
    if(is_alpha(ch)) {
        const char *s = c->p;

        while(is_alpha(at(c, 0)) || is_digit(at(c, 0))) c->p++;
        if(c->p - s == 1 && *s == 'L' && at(c, 0) == '\'') {
            lex_char(c, t, 1);
            return;
        }
        if(c->p - s == 1 && *s == 'L' && at(c, 0) == '"') {
            error_here(c, "wide string literals are not supported");
            lex_string(c, t);
            return;
        }
        if(c->p - s > MAX_IDENT) {
            error_here(c, "an identifier too long");
            s = c->p - MAX_IDENT;
        }
        t->id = c1_ident(c, s, (int)(c->p - s));
        t->kind = t->id->kw ? t->id->kw : T_IDENT;
        return;
    }
    if(is_digit(ch) || (ch == '.' && is_digit(at(c, 1)))) {
        lex_number(c, t);
        return;
    }
    if(ch == '"') {
        lex_string(c, t);
        return;
    }
    if(ch == '\'') {
        lex_char(c, t, 0);
        return;
    }
    for(i = 0; i < sizeof(puncts) / sizeof(puncts[0]); i++) {
        size_t n = strlen(puncts[i].text);

        if((size_t)(c->end - c->p) >= n && !memcmp(c->p, puncts[i].text, n)) {
            c->p += n;
            t->kind = puncts[i].kind;
            return;
        }
    }
    c->p++;
    if(strchr("[](){}.&*+-~!/%<>^|?:;=,", ch) && ch) {
        t->kind = ch;
        return;
    }
    c->tok.line = c->line;                      /* a byte no rule of the grammar takes: said, and skipped */
    c->tok.file = c->file;
    if(ch >= 32 && ch < 127) c1_error(c, "a stray '%c'", ch);
    else c1_error(c, "a stray byte 0x%02x", (unsigned)ch);
    goto again;
}

void c1_next(struct cc *c) {
    if(c->has_ahead) {
        c->tok = c->ahead;
        c->has_ahead = 0;
        return;
    }
    lex(c, &c->tok);
}

struct tok *c1_peek(struct cc *c) {
    if(!c->has_ahead) {
        struct tok keep = c->tok;               /* the lexer's messages borrow tok's place */

        lex(c, &c->ahead);
        c->tok = keep;
        c->has_ahead = 1;
    }
    return &c->ahead;
}

int c1_accept(struct cc *c, int kind) {
    if(c->tok.kind != kind) return 0;
    c1_next(c);
    return 1;
}

const char *c1_tok_name(struct cc *c, int kind, char *buf) {
    static const char *const names[] = {
        "the end of the file", "a name", "a number", "a number", "a string",
        "'->'", "'++'", "'--'", "'<<'", "'>>'", "'<='", "'>='", "'=='", "'!='", "'&&'", "'||'", "'...'",
        "'+='", "'-='", "'*='", "'/='", "'%='", "'&='", "'|='", "'^='", "'<<='", "'>>='"
    };

    (void)c;
    if(kind < 256) {
        buf[0] = '\'';
        buf[1] = (char)kind;
        buf[2] = '\'';
        buf[3] = 0;
        return buf;
    }
    if(kind - 256 < (int)(sizeof(names) / sizeof(names[0]))) return names[kind - 256];
    return "a keyword";
}

void c1_expect(struct cc *c, int kind) {
    char a[8], b[8];

    if(c->tok.kind == kind) {
        c1_next(c);
        return;
    }
    if(c->tok.kind == T_IDENT || c->tok.kind >= K_AUTO)
        c1_error(c, "expected %s before '%s'", c1_tok_name(c, kind, a), c->tok.id ? c->tok.id->name : "?");
    else c1_error(c, "expected %s before %s", c1_tok_name(c, kind, a), c1_tok_name(c, c->tok.kind, b));
}
