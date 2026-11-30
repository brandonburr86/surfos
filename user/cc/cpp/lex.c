/*
SurfOS C toolchain: the preprocessor's lexer
----------------------
File: lex.c     Date: 11/22/26
----------------------
A file is made ready once, in place (cpp_clean()): every backslash at the end of a line goes with
its newline, as C's second phase has it, and the places are kept so that lines are still counted
as the file has them. After that a token is always a run of bytes of the text, and cpp_lex() cuts
the text into the preprocessing tokens of C99 6.4, a comment counting as white space.

In assembly (cpp_opts' assembler) a quote that is not closed is not said at all: a comment may say
"don't". The rest of what that mode does is in direct.c.

Two things are taken that C99's letter does not have, because every other compiler takes them and a
program must not come to mean something else here without a word: a backslash with blanks between
it and its newline still joins the lines, with a warning (but inside a comment, where it changes
nothing); and a quote that is not closed on its line is one token to the line's end, so that no
comment opens in the rest of a line of prose with an apostrophe in it.

There are no trigraphs: ??/ and the rest are the characters they look like.
*/

#include <string.h>
#include "cpp.h"

const char *const cpp_punct[P_COUNT] = {
    "%:%:",
    "...", "<<=", ">>=",
    "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "*=", "/=", "%=",
    "+=", "-=", "&=", "^=", "|=", "##",
    "<:", ":>", "<%", "%>", "%:",
    "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-",
    "~", "!", "/", "%", "<", ">", "^", "|", "?", ":", ";", "=",
    ",", "#"
};

static int is_digit(int ch) {
    return ch >= '0' && ch <= '9';
}

static int is_ident_start(int ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static int is_ident_char(int ch) {
    return is_ident_start(ch) || is_digit(ch);
}

/* Takes the line splices out of text and makes \r\n a newline, in place; the text then ends with a
   newline and has a 0 after it. *splice gets the offsets (in the new text) where a splice was, for
   the caller to free, with SPLICE_BLANK where blanks stood between the backslash and the newline, and
   SPLICE_LAST on a backslash that ends the file and so has no line to join: the lexer says both when it
   comes by, since in a comment they are nothing. In the text of a -D the last backslash is the value's
   and stays. 0, or -1 when memory ran out. */
int cpp_clean(struct cpp *c, struct tc_buf *text, unsigned long **splice, size_t *nsplice) {
    unsigned long *sp = NULL, *grown;
    size_t r = 0, w = 0, n, k, ns = 0, cap = 0, last = 0;
    int blank;
    char *p;

    *splice = NULL;
    *nsplice = 0;
    if(tc_buf_reserve(text, 2)) return -1;              /* the newline a file may lack, and the 0 */
    p = text->p;
    n = text->len;
    while(r < n) {
        if(p[r] == '\\') {
            for(k = r + 1; k < n && (p[k] == ' ' || p[k] == '\t' || p[k] == '\f' || p[k] == '\v'); k++) { }
            blank = k > r + 1;
            if(k < n && p[k] == '\r' && k + 1 < n && p[k + 1] == '\n') k++;
            if(k < n ? p[k] == '\n' : !c->option) {      /* a splice, or the backslash that ends the file */
                if(ns == cap) {
                    cap = cap ? cap * 2 : 64;
                    grown = tc_realloc(sp, cap * sizeof(*sp));
                    if(!grown) {
                        tc_free(sp);
                        return -1;
                    }
                    sp = grown;
                }
                sp[ns++] = (unsigned long)w | (blank && k < n ? SPLICE_BLANK : 0);
                r = k < n ? k + 1 : n;
                last = ns;
                continue;
            }
        }
        if(p[r] == '\r' && r + 1 < n && p[r + 1] == '\n') {
            r++;
            continue;
        }
        last = 0;
        p[w++] = p[r++];
    }
    if(last) sp[last - 1] = (sp[last - 1] & SPLICE_AT) | SPLICE_LAST;  /* nothing came after it: that is said, alone */
    if(w == 0 || p[w - 1] != '\n') p[w++] = '\n';
    p[w] = 0;
    text->len = w;
    *splice = sp;
    *nsplice = ns;
    return 0;
}

void cpp_lex_init(struct lexer *lx, const char *p, size_t n, unsigned long *splice, size_t nsplice) {
    lx->base = lx->p = p;
    lx->end = p + n;
    lx->splice = splice;
    lx->nsplice = nsplice;
    lx->si = 0;
    lx->line = 1;
    lx->bol = 1;
}

/* One line on. #line may have set the count to the largest number an int surely holds: it stays there. */
static void next_line(struct lexer *lx) {
    if(lx->line < CPP_LINE_MAX) lx->line++;
}

/* The splices up to at each stood for a line of the file. One that had blanks after its backslash, and one
   that ended the file, is said once (the lexer may come by twice, when it looked ahead), unless quiet: it
   lies in a comment, where it joins nothing that matters. */
static void count_splices(struct cpp *c, struct lexer *lx, const char *at, int quiet) {
    unsigned long off = (unsigned long)(at - lx->base);

    while(lx->si < lx->nsplice && (lx->splice[lx->si] & SPLICE_AT) <= off) {
        if((lx->splice[lx->si] & ~SPLICE_AT) && !quiet) {
            if(lx->splice[lx->si] & SPLICE_LAST)
                cpp_say(c, TC_WARNING, lx->line, "the file ends in a \\ with no line after it to join: the \\ is dropped");
            else
                cpp_say(c, TC_WARNING, lx->line, "white space between a \\ and the end of its line: the lines are joined all the same");
            lx->splice[lx->si] &= SPLICE_AT;
        }
        next_line(lx);
        lx->si++;
    }
}

/* After the literal that the quote at q opens and close ends, or NULL when its line ends first. */
static const char *quoted_end(const char *q, const char *end, int close, int escapes) {
    for(q++; q < end && *q != '\n'; q++) {
        if(*q == close) return q + 1;
        if(*q == '\\' && escapes && q + 1 < end && q[1] != '\n') q++;
    }
    return NULL;
}

/* The next token of lx, into r. A line ends with T_NL; at the text's end every call gives T_EOF. */
void cpp_lex(struct cpp *c, struct lexer *lx, struct raw *r, int flags) {
    const char *p = lx->p, *end = lx->end, *q;
    int space = 0, indent = 0, ch, i, line;

    for(;;) {                                           /* white space and comments, to this line's end at most */
        if(p >= end) break;
        ch = *p;
        if(ch == ' ' || ch == '\f' || ch == '\v' || ch == '\r') {
            p++;
            indent++;
        } else if(ch == '\t') {
            p++;
            indent = (indent / 8 + 1) * 8;
        } else if(ch == '/' && p + 1 < end && p[1] == '/') {
            while(p < end && *p != '\n') p++;
        } else if(ch == '/' && p + 1 < end && p[1] == '*') {
            count_splices(c, lx, p, 0);
            line = lx->line;
            for(q = p + 2; ; q++) {
                if(q >= end) {
                    if(!(flags & LEX_NOCOMMENT)) cpp_say(c, TC_ERROR, line, "unterminated comment");
                    break;
                }
                if(*q == '*' && q + 1 < end && q[1] == '/') {
                    q += 2;
                    break;
                }
                if(*q == '\n') next_line(lx);
            }
            count_splices(c, lx, q - 1, 1);             /* those inside it join nothing that matters */
            p = q;
            indent++;
        } else break;
        space = 1;
        if(indent > 250) indent = 250;
    }

    count_splices(c, lx, p, 0);
    r->space = space;
    r->bol = lx->bol;
    r->indent = indent;
    r->line = lx->line;
    r->punct = 0;
    r->s = p;
    if(p >= end) {
        r->kind = T_EOF;
        r->n = 0;
        lx->p = p;
        return;
    }
    ch = (unsigned char)*p;
    if(ch == '\n') {
        r->kind = T_NL;
        r->n = 1;
        lx->p = p + 1;
        next_line(lx);
        lx->bol = 1;
        return;
    }
    lx->bol = 0;
    q = NULL;

    if(is_ident_start(ch)) {
        for(q = p + 1; q < end && is_ident_char((unsigned char)*q); q++) { }
        r->kind = T_IDENT;
        if(ch == 'L' && q == p + 1 && q < end && (*q == '\'' || *q == '"')) {
            p = q;                                      /* a wide literal: the quote is looked at below */
            ch = *p;
            q = NULL;
        }
    } else if(is_digit(ch) || (ch == '.' && p + 1 < end && is_digit((unsigned char)p[1]))) {
        for(q = p + 1; q < end; q++) {                  /* a preprocessing number: 1e+5 and 0x1p-3 are one token */
            if((*q == '+' || *q == '-') && (q[-1] == 'e' || q[-1] == 'E' || q[-1] == 'p' || q[-1] == 'P')) continue;
            if(!is_ident_char((unsigned char)*q) && *q != '.') break;
        }
        r->kind = T_NUMBER;
    }

    if(!q && (ch == '"' || ch == '\'')) {
        if((flags & LEX_HEADER) && ch == '"' && p == r->s) {
            q = quoted_end(p, end, '"', 0);             /* a file's name has no escapes */
            if(q) r->kind = T_HEADER;
        } else {
            q = quoted_end(p, end, ch, 1);
            if(q) r->kind = ch == '"' ? T_STRING : T_CHAR;
        }
        if(!q && p != r->s) {                           /* the L before it is a name after all, and the quote */
            q = p;                                      /* is the next token: that call says what is wrong */
            r->kind = T_IDENT;
        } else if(!q) {                                 /* never closed: one token to the line's end, as other */
            if(!(flags & LEX_NOQUOTE) && !(c->o && c->o->assembler))    /* in assembly an apostrophe is prose */
                cpp_say(c, TC_ERROR, r->line, "missing terminating %c character", ch);
            for(q = p + 1; q < end && *q != '\n'; q++) { }      /* compilers have it: nothing in it opens a comment */
            r->kind = T_OTHER;
        }
    }
    if(!q && (flags & LEX_HEADER) && ch == '<') {
        q = quoted_end(p, end, '>', 0);
        if(q) r->kind = T_HEADER;
    }
    if(!q && memchr("[](){}.&*+-~!/%<>^|?:;=,#", ch, 25)) {        /* (only these begin one: @ and $ are found */
        for(i = 0; i < P_COUNT; i++) {                              /* to be nothing without asking all of them) */
            const char *s = cpp_punct[i];
            size_t k;

            if(s[0] != ch) continue;
            k = strlen(s);
            if((size_t)(end - p) >= k && !memcmp(p, s, k)) {
                q = p + k;
                r->kind = T_PUNCT;
                r->punct = i;
                break;
            }
        }
    }
    if(!q) {
        q = p + 1;
        r->kind = T_OTHER;
    }
    r->n = (size_t)(q - r->s);
    lx->p = q;
}

/* 1 when t written straight after a token of that kind, punctuator and last byte would be read as other
   tokens than the two: a + after a +, a name after a name. The answer may be 1 more often than it must. */
int cpp_need_space(int pkind, int ppunct, int plast, const struct tok *t) {
    int first = t->n ? (unsigned char)t->s[0] : 0, i;
    const char *a;
    size_t la;

    switch(pkind) {
    case T_IDENT:
        return is_ident_char(first) || t->kind == T_CHAR || t->kind == T_STRING;
    case T_NUMBER:
        if(is_ident_char(first) || first == '.') return 1;
        return (first == '+' || first == '-') && (plast == 'e' || plast == 'E' || plast == 'p' || plast == 'P');
    case T_PUNCT:
        if(t->kind != T_PUNCT && t->kind != T_NUMBER) return 0;
        if(t->kind == T_NUMBER) return ppunct == P_DOT || first == '.';
        if(ppunct == P_SLASH && (first == '/' || first == '*')) return 1;
        a = cpp_punct[ppunct];                          /* would the two begin a longer punctuator? */
        la = strlen(a);
        for(i = 0; i < P_COUNT; i++) {
            const char *s = cpp_punct[i];

            if(strlen(s) > la && !strncmp(s, a, la) && s[la] == first) return 1;
        }
        return 0;
    default:
        return 0;
    }
}
