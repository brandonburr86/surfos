/*
SurfOS user program: wstory
--------------------
File: zmachine.c  Date: 12/10/26
--------------------
The Z-machine (zmachine.h), written from "The Z-Machine Standards Document" 1.1: its sections
are cited where a rule is applied (1 memory, 3 text, 4 instructions, 5 routines, 6 the stack and
variables, 7 output streams, 8 the screen, 10 input, 11 the header, 12 objects, 13 the
dictionary, 14 and 15 the opcodes). Saved games follow Quetzal 1.4: IFhd, CMem (the dynamic
memory XORed with the file's, runs of zeros counted) or UMem when read, and Stks (each frame's
return address, locals, arguments given and evaluation stack, a dummy frame first for the main
routine).

What is left out: version 6 (refused at load), timed input (the header says it is not there,
11.1), sounds (sound_effect does nothing but its beeps' silence), the transcript and command
streams (output_stream 2 only sets the header's bit), the save and restore of a table (they
answer 0: failure, as 15 allows), and fonts other than 1 and 4.
*/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "zmachine.h"

#define ERR(...) do { if(z->state != ZM_ERROR) { snprintf(z->error, sizeof(z->error), __VA_ARGS__); z->state = ZM_ERROR; } } while(0)

/**** memory (section 1) ****/

static unsigned rb(struct zm *z, unsigned a) {
    if(a >= z->size) { ERR("read past the story's end (%05x)", a); return 0; }
    return z->mem[a];
}

static unsigned rw(struct zm *z, unsigned a) {
    if(a + 1 >= z->size) { ERR("read past the story's end (%05x)", a); return 0; }
    return (unsigned)z->mem[a] << 8 | z->mem[a + 1];
}

static void wb(struct zm *z, unsigned a, unsigned v) {
    if(a >= z->dyn_end) { ERR("write to static memory (%05x)", a); return; }
    z->mem[a] = (unsigned char)v;
}

static void ww(struct zm *z, unsigned a, unsigned v) {
    wb(z, a, v >> 8);
    wb(z, a + 1, v);
}

static unsigned hdr(const struct zm *z, unsigned a) {
    return (unsigned)z->mem[a] << 8 | z->mem[a + 1];
}

static unsigned unpack(struct zm *z, unsigned p, int string) {
    switch(z->version) {
    case 1: case 2: case 3: return p * 2;
    case 4: case 5: return p * 4;
    case 7: return p * 4 + 8 * hdr(z, string ? 0x2A : 0x28);
    default: return p * 8;
    }
}

/**** the header (section 11) ****/

static void set_header(struct zm *z) {
    unsigned char *h = z->mem;
    if(z->version <= 3) {
        h[1] &= ~(0x10 | 0x40);                         /* a status line; a fixed font by default */
        h[1] |= 0x20;                                   /* split screen available */
    } else {
        h[1] |= 0x01 | 0x04 | 0x08 | 0x10;              /* colours (version 5), bold, italic, fixed */
        if(z->version < 5) h[1] &= ~0x01;
        h[1] &= ~(0x02 | 0x20 | 0x80);                  /* no pictures, no sounds, no timed input */
        h[0x1E] = 6;                                    /* an IBM PC (the standard's list) */
        h[0x1F] = 'S';
        h[0x20] = (unsigned char)z->scr->rows;
        h[0x21] = (unsigned char)z->scr->cols;
        if(z->version >= 5) {
            h[0x22] = (unsigned char)(z->scr->cols >> 8); h[0x23] = (unsigned char)z->scr->cols;
            h[0x24] = (unsigned char)(z->scr->rows >> 8); h[0x25] = (unsigned char)z->scr->rows;
            h[0x26] = 1; h[0x27] = 1;                   /* units are characters */
            h[0x2C] = 9; h[0x2D] = 2;                   /* white on black ... the window's own colours */
        }
    }
    h[0x11] &= ~(0x08 | 0x20 | 0x80);                   /* flags 2: no pictures, mouse or sounds */
    h[0x32] = 1; h[0x33] = 0;                           /* standard 1.0 */
}

int zm_load(struct zm *z, const unsigned char *file, unsigned n, struct screen *scr, unsigned seed) {
    unsigned len, scale;
    memset(z, 0, sizeof(*z));
    z->scr = scr;
    z->state = ZM_ERROR;
    if(n < 64) { snprintf(z->error, sizeof(z->error), "not a story file: too short"); return -1; }
    z->version = file[0];
    if(z->version < 1 || z->version > 8 || z->version == 6) {
        snprintf(z->error, sizeof(z->error), z->version == 6 ? "a version 6 story: not supported" :
                 "not a story file (version %d)", z->version);
        return -1;
    }
    if(n > ZM_MAX_FILE) { snprintf(z->error, sizeof(z->error), "too big for a story file"); return -1; }
    scale = z->version <= 3 ? 2 : z->version <= 5 ? 4 : 8;
    len = ((unsigned)file[0x1A] << 8 | file[0x1B]) * scale;
    z->size = len && len <= n ? len : n;
    z->mem = malloc(n);
    if(!z->mem) { snprintf(z->error, sizeof(z->error), "no memory for the story"); return -1; }
    memcpy(z->mem, file, n);
    z->dyn_end = hdr(z, 0x0E);
    if(z->dyn_end < 64 || z->dyn_end > z->size || z->dyn_end > 0x10000) {
        free(z->mem);
        z->mem = NULL;
        snprintf(z->error, sizeof(z->error), "not a story file: its dynamic memory");
        return -1;
    }
    z->orig = malloc(z->dyn_end);
    if(!z->orig) { free(z->mem); z->mem = NULL; snprintf(z->error, sizeof(z->error), "no memory for the story"); return -1; }
    memcpy(z->orig, file, z->dyn_end);
    z->abbrevs = hdr(z, 0x18);
    z->objects = hdr(z, 0x0A);
    z->globals = hdr(z, 0x0C);
    z->dict = hdr(z, 0x08);
    z->alphabet = z->version >= 5 ? hdr(z, 0x34) : 0;
    z->terminators = z->version >= 5 ? hdr(z, 0x2E) : 0;
    if(z->version >= 5 && hdr(z, 0x36)) {
        unsigned ext = hdr(z, 0x36);
        if(ext + 7 < z->size && hdr(z, ext) >= 3) z->unicode = hdr(z, ext + 6);
    }
    z->start_pc = hdr(z, 0x06);
    z->rng = seed ? seed : 0x2545F491u;
    z->state = ZM_RUNNING;
    return zm_restart(z);
}

int zm_restart(struct zm *z) {
    unsigned keep = z->mem[0x11] & 3;                   /* 6.1.3: the transcript and fixed-font bits stay */
    memcpy(z->mem, z->orig, z->dyn_end);
    z->mem[0x11] = (unsigned char)((z->mem[0x11] & ~3u) | keep);
    set_header(z);
    z->sp = z->fp = 0;
    z->pc = z->start_pc;
    z->s3_depth = 0;
    z->screen_on = 1;
    z->state = ZM_RUNNING;
    scr_erase(z->scr, -1);
    scr_style(z->scr, 0);
    return 0;
}

void zm_resized(struct zm *z) {
    if(z->mem) set_header(z);                           /* the screen's size, for the story's next look (8.4) */
}

void zm_free(struct zm *z) {
    int i;
    for(i = 0; i < ZM_UNDO; i++) { free(z->undo[i].dyn); z->undo[i].dyn = NULL; }
    free(z->mem);
    free(z->orig);
    free(z->save_buf);
    z->mem = z->orig = z->save_buf = NULL;
}

const char *zm_error(const struct zm *z) {
    return z->error;
}

unsigned zm_release(const struct zm *z) {
    return hdr(z, 0x02);
}

void zm_serial(const struct zm *z, char out[7]) {
    int i;
    for(i = 0; i < 6; i++) out[i] = z->mem[0x12 + i] >= 32 && z->mem[0x12 + i] < 127 ? (char)z->mem[0x12 + i] : '?';
    out[6] = 0;
}

/**** the stack and variables (section 6) ****/

static void push(struct zm *z, unsigned v) {
    if(z->sp >= ZM_STACK) { ERR("the stack overflowed"); return; }
    z->stack[z->sp++] = (unsigned short)v;
}

static unsigned pop(struct zm *z) {
    unsigned base = z->fp ? z->frames[z->fp - 1].sp : 0;
    if(z->sp <= base) { ERR("the stack underflowed"); return 0; }
    return z->stack[--z->sp];
}

static unsigned peek(struct zm *z) {
    unsigned base = z->fp ? z->frames[z->fp - 1].sp : 0;
    if(z->sp <= base) { ERR("the stack underflowed"); return 0; }
    return z->stack[z->sp - 1];
}

static unsigned get_var(struct zm *z, unsigned v) {
    if(v == 0) return pop(z);
    if(v < 16) {
        if(!z->fp || v > z->frames[z->fp - 1].nlocals) { ERR("local variable %u does not exist", v); return 0; }
        return z->frames[z->fp - 1].locals[v - 1];
    }
    return rw(z, z->globals + 2 * (v - 16));
}

static void set_var(struct zm *z, unsigned v, unsigned val) {
    val &= 0xFFFF;
    if(v == 0) { push(z, val); return; }
    if(v < 16) {
        if(!z->fp || v > z->frames[z->fp - 1].nlocals) { ERR("local variable %u does not exist", v); return; }
        z->frames[z->fp - 1].locals[v - 1] = (unsigned short)val;
        return;
    }
    ww(z, z->globals + 2 * (v - 16), val);
}

/* the indirect forms (6.3.4): the stack's top read or replaced in place */
static unsigned get_var_ind(struct zm *z, unsigned v) {
    return v == 0 ? peek(z) : get_var(z, v);
}

static void set_var_ind(struct zm *z, unsigned v, unsigned val) {
    if(v == 0) { pop(z); push(z, val & 0xFFFF); }
    else set_var(z, v, val);
}

/**** text (section 3) ****/

static const unsigned short zscii_default[69] = {
    0xe4, 0xf6, 0xfc, 0xc4, 0xd6, 0xdc, 0xdf, 0xbb, 0xab, 0xeb, 0xef, 0xff, 0xcb, 0xcf, 0xe1, 0xe9, 0xed, 0xf3,
    0xfa, 0xfd, 0xc1, 0xc9, 0xcd, 0xd3, 0xda, 0xdd, 0xe0, 0xe8, 0xec, 0xf2, 0xf9, 0xc0, 0xc8, 0xcc, 0xd2, 0xd9,
    0xe2, 0xea, 0xee, 0xf4, 0xfb, 0xc2, 0xca, 0xce, 0xd4, 0xdb, 0xe5, 0xc5, 0xf8, 0xd8, 0xe3, 0xf1, 0xf5, 0xc3,
    0xd1, 0xd5, 0xe6, 0xc6, 0xe7, 0xc7, 0xfe, 0xf0, 0xde, 0xd0, 0xa3, 0x153, 0x152, 0xa1, 0xbf,
};

static unsigned zscii_unicode(struct zm *z, unsigned c) {
    if(c >= 155 && c <= 251) {
        if(z->unicode) {
            unsigned n = rb(z, z->unicode);
            return c - 155 < n ? rw(z, z->unicode + 1 + 2 * (c - 155)) : '?';
        }
        return c - 155 < 69 ? zscii_default[c - 155] : '?';
    }
    return c;
}

int zm_unicode_to_zscii(const struct zm *z, unsigned cp) {
    unsigned i;
    if(cp >= 32 && cp <= 126) return (int)cp;
    if(z->unicode) {
        unsigned n = z->mem[z->unicode];
        for(i = 0; i < n && z->unicode + 2 + 2 * i < z->size; i++)
            if(((unsigned)z->mem[z->unicode + 1 + 2 * i] << 8 | z->mem[z->unicode + 2 + 2 * i]) == cp) return (int)(155 + i);
        return 0;
    }
    for(i = 0; i < 69; i++) if(zscii_default[i] == cp) return (int)(155 + i);
    return 0;
}

/* output: stream 3 takes everything while it is on (7.1.2.2); else the screen */
static void out_zscii(struct zm *z, unsigned c) {
    if(c == 0) return;
    if(z->capture) {                                    /* the status line's name, as UTF-8 */
        char u[4];
        int k = scr_utf8(zscii_unicode(z, c < 32 ? ' ' : c), u);
        if(z->cap_n + k <= ZM_CAPTURE) { memcpy(z->capture + z->cap_n, u, (size_t)k); z->cap_n += k; }
        return;
    }
    if(z->s3_depth) {
        int d = z->s3_depth - 1;
        unsigned at = z->s3_table[d] + 2 + z->s3_len[d];
        if(c > 1023) c = '?';
        if(c == 10) c = 13;
        wb(z, at, c);
        z->s3_len[d]++;
        return;
    }
    if(!z->screen_on) return;
    if(c == 13 || c == 10) { scr_put(z->scr, 10); return; }
    if(c == 9) c = ' ';
    if(c < 32 && c != 11) return;
    if(c == 11) c = ' ';
    scr_put(z->scr, zscii_unicode(z, c));
}

static void out_unicode(struct zm *z, unsigned cp) {
    if(z->s3_depth) { int c = zm_unicode_to_zscii(z, cp); out_zscii(z, c ? (unsigned)c : '?'); return; }
    if(z->screen_on) scr_put(z->scr, cp);
}

static void out_str(struct zm *z, const char *s) {
    while(*s) out_zscii(z, (unsigned char)*s++);
}

static unsigned alpha(struct zm *z, int a, int i) {        /* the ZSCII of z-char i (6..31) in alphabet a */
    static const char *const a2v1 = " 0123456789.,!?_#'\"/\\<-:()";
    static const char *const a2 = " \r0123456789.,!?_#'\"/\\-:()";
    if(z->alphabet) return rb(z, z->alphabet + 26 * a + i - 6);
    if(a == 0) return (unsigned)('a' + i - 6);
    if(a == 1) return (unsigned)('A' + i - 6);
    return (unsigned char)(z->version == 1 ? a2v1 : a2)[i - 6];
}

/* the z-string at a, printed; its end's address back */
static unsigned decode(struct zm *z, unsigned a, int depth) {
    int shift = 0, lock = 0, abbrev = -1, esc = 0, esc_hi = 0, done = 0;
    while(!done && z->state != ZM_ERROR) {
        unsigned w = rw(z, a), k;
        a += 2;
        done = w >> 15;
        for(k = 0; k < 3; k++) {
            int c = (int)(w >> (10 - 5 * k)) & 31, al = shift ? shift - 1 : lock;
            shift = 0;
            if(abbrev >= 0) {
                unsigned entry = z->abbrevs + 2 * (32 * (unsigned)abbrev + (unsigned)c);
                if(depth) { ERR("an abbreviation inside an abbreviation"); return a; }
                decode(z, rw(z, entry) * 2, 1);
                abbrev = -1;
                continue;
            }
            if(esc == 1) { esc_hi = c; esc = 2; continue; }
            if(esc == 2) { out_zscii(z, (unsigned)(esc_hi << 5 | c)); esc = 0; continue; }
            if(c == 0) { out_zscii(z, ' '); continue; }
            if(z->version == 1 && c == 1) { out_zscii(z, 13); continue; }
            if(c <= 3 && (z->version >= 3 || (z->version == 2 && c == 1))) { abbrev = c - 1; continue; }
            if(z->version <= 2 && c >= 2 && c <= 5) {          /* shifts: up (A0 to A1 ...) and down, once or locked */
                int to = c == 2 || c == 4 ? (lock + 1) % 3 : (lock + 2) % 3;
                if(c >= 4) lock = to; else shift = to + 1;
                continue;
            }
            if(c == 4 || c == 5) { shift = c == 4 ? 2 : 3; continue; }
            if(al == 2 && c == 6) { esc = 1; continue; }
            if(al == 2 && c == 7 && z->version >= 2) { out_zscii(z, 13); continue; }
            out_zscii(z, alpha(z, al, c));
        }
    }
    return a;
}

/* text encoded for the dictionary (13.3, 3.7): n z-chars (6 or 9), the last word's top bit set */
static void encode(struct zm *z, const unsigned char *zs, int len, unsigned short *out) {
    int zc[12], n = 0, want = z->version <= 3 ? 6 : 9, i, a, k;
    for(i = 0; i < len && n < want; i++) {
        unsigned c = zs[i];
        int found = -1, in = -1;
        for(a = 0; a < 3 && found < 0; a++)
            for(k = 6; k < 32; k++) {
                if(a == 2 && (k == 6 || (k == 7 && z->version >= 2))) continue;
                if(alpha(z, a, k) == c) { found = k; in = a; break; }
            }
        if(found >= 0 && in == 0) zc[n++] = found;
        else if(found >= 0) {
            zc[n++] = z->version <= 2 ? (in == 1 ? 2 : 3) : (in == 1 ? 4 : 5);
            if(n < want) zc[n++] = found;
        } else {                                        /* a ten-bit escape */
            zc[n++] = z->version <= 2 ? 3 : 5;
            if(n < want) zc[n++] = 6;
            if(n < want) zc[n++] = (int)(c >> 5) & 31;
            if(n < want) zc[n++] = (int)c & 31;
        }
    }
    while(n < want) zc[n++] = 5;
    for(i = 0; i < want / 3; i++) out[i] = (unsigned short)(zc[3 * i] << 10 | zc[3 * i + 1] << 5 | zc[3 * i + 2]);
    out[want / 3 - 1] |= 0x8000;
}

/**** objects (section 12) ****/

static unsigned obj_addr(struct zm *z, unsigned o) {
    if(o == 0 || (z->version <= 3 && o > 255)) { ERR("object %u does not exist", o); return 0; }
    return z->version <= 3 ? z->objects + 62 + 9 * (o - 1) : z->objects + 126 + 14 * (o - 1);
}

static unsigned rel(struct zm *z, unsigned o, int which) {      /* 0 parent, 1 sibling, 2 child */
    unsigned a = obj_addr(z, o);
    if(!a) return 0;
    return z->version <= 3 ? rb(z, a + 4 + (unsigned)which) : rw(z, a + 6 + 2 * (unsigned)which);
}

static void set_rel(struct zm *z, unsigned o, int which, unsigned v) {
    unsigned a = obj_addr(z, o);
    if(!a) return;
    if(z->version <= 3) wb(z, a + 4 + (unsigned)which, v);
    else ww(z, a + 6 + 2 * (unsigned)which, v);
}

static int attr(struct zm *z, unsigned o, unsigned n, int set) {   /* set: -1 read, 0 clear, 1 set */
    unsigned a = obj_addr(z, o), b;
    if(!a) return 0;
    if(n >= (z->version <= 3 ? 32u : 48u)) { ERR("attribute %u does not exist", n); return 0; }
    b = rb(z, a + n / 8);
    if(set < 0) return (b >> (7 - n % 8)) & 1;
    if(set) b |= 0x80u >> (n % 8); else b &= ~(0x80u >> (n % 8));
    wb(z, a + n / 8, b);
    return 0;
}

static unsigned props(struct zm *z, unsigned o) {
    unsigned a = obj_addr(z, o);
    return a ? rw(z, a + (z->version <= 3 ? 7 : 12)) : 0;
}

/* the property at a: its number and data's length and address; 0 at the list's end */
static unsigned prop_at(struct zm *z, unsigned a, unsigned *len, unsigned *data) {
    unsigned b = rb(z, a);
    if(!b) return 0;
    if(z->version <= 3) { *len = (b >> 5) + 1; *data = a + 1; return b & 31; }
    if(b & 0x80) {
        *len = rb(z, a + 1) & 63;
        if(!*len) *len = 64;
        *data = a + 2;
    } else { *len = b & 0x40 ? 2 : 1; *data = a + 1; }
    return b & 63;
}

static unsigned first_prop(struct zm *z, unsigned o) {
    unsigned p = props(z, o);
    return p ? p + 1 + 2 * rb(z, p) : 0;
}

static unsigned find_prop(struct zm *z, unsigned o, unsigned n, unsigned *len) {    /* its data's address, 0 */
    unsigned a = first_prop(z, o), num, l, d, guard = 0;
    if(!a) return 0;
    while(z->state != ZM_ERROR && guard++ < 1000 && (num = prop_at(z, a, &l, &d)) != 0) {
        if(num == n) { *len = l; return d; }
        if(num < n) return 0;                           /* in descending order (12.4) */
        a = d + l;
    }
    return 0;
}

static unsigned prop_len(struct zm *z, unsigned data) {
    unsigned b;
    if(!data) return 0;
    b = rb(z, data - 1);
    if(z->version <= 3) return (b >> 5) + 1;
    if(b & 0x80) return (b & 63) ? b & 63 : 64;
    return b & 0x40 ? 2 : 1;
}

static void remove_obj(struct zm *z, unsigned o) {
    unsigned p = rel(z, o, 0), c, guard = 0;
    if(!p) return;
    c = rel(z, p, 2);
    if(c == o) set_rel(z, p, 2, rel(z, o, 1));
    else
        while(c && guard++ < 65535 && z->state != ZM_ERROR) {
            unsigned next = rel(z, c, 1);
            if(next == o) { set_rel(z, c, 1, rel(z, o, 1)); break; }
            c = next;
        }
    set_rel(z, o, 0, 0);
    set_rel(z, o, 1, 0);
}

static void print_obj(struct zm *z, unsigned o) {
    unsigned p = props(z, o);
    if(p && rb(z, p)) decode(z, p + 1, 0);
}

/**** the dictionary (section 13) ****/

static unsigned lookup(struct zm *z, unsigned dict, const unsigned char *word, int len) {
    unsigned short key[3];
    unsigned ns = rb(z, dict), elen = rb(z, dict + 1 + ns), base = dict + 4 + ns, i, k, kb = z->version <= 3 ? 4 : 6;
    int n = (short)rw(z, dict + 2 + ns);
    encode(z, word, len, key);
    if(n < 0) n = -n;
    if(elen < kb) return 0;
    for(i = 0; i < (unsigned)n && z->state != ZM_ERROR; i++) {
        unsigned e = base + i * elen;
        for(k = 0; k < kb / 2; k++) if(rw(z, e + 2 * k) != key[k]) break;
        if(k == kb / 2) return e;
    }
    return 0;
}

static void tokenise(struct zm *z, unsigned text, unsigned parse, unsigned dict, int flag) {
    unsigned char buf[256];
    int len, start, i, words = 0, max = (int)rb(z, parse), off = z->version >= 5 ? 2 : 1;
    unsigned ns;
    if(!dict) dict = z->dict;
    ns = rb(z, dict);
    if(z->version >= 5) {
        len = (int)rb(z, text + 1);
        for(i = 0; i < len && i < 255; i++) buf[i] = (unsigned char)rb(z, text + 2 + (unsigned)i);
    } else {
        for(len = 0; len < 255 && (buf[len] = (unsigned char)rb(z, text + 1 + (unsigned)len)) != 0; len++) {}
    }
    if(len > 255) len = 255;
    for(i = 0; i < len && words < max;) {
        int is_sep = 0;
        unsigned k;
        if(buf[i] == ' ') { i++; continue; }
        for(k = 0; k < ns; k++) if(rb(z, dict + 1 + k) == buf[i]) is_sep = 1;
        start = i;
        if(is_sep) i++;
        else
            while(i < len && buf[i] != ' ') {
                for(k = 0, is_sep = 0; k < ns; k++) if(rb(z, dict + 1 + k) == buf[i]) is_sep = 1;
                if(is_sep) break;
                i++;
            }
        {
            unsigned e = lookup(z, dict, buf + start, i - start), at = parse + 2 + 4 * (unsigned)words;
            if(e || !flag) {
                ww(z, at, e);
                wb(z, at + 2, (unsigned)(i - start));
                wb(z, at + 3, (unsigned)(start + off));
            }
            words++;
        }
    }
    wb(z, parse + 1, (unsigned)words);
}

/**** routines (section 5) ****/

static void call(struct zm *z, unsigned packed, const unsigned *args, int argc, int store) {
    unsigned a, n, i;
    struct zframe *f;
    if(!packed) { if(store >= 0) set_var(z, (unsigned)store, 0); return; }
    a = unpack(z, packed, 0);
    n = rb(z, a);
    if(n > 15) { ERR("a routine with %u locals at %05x", n, a); return; }
    if(z->fp >= ZM_FRAMES) { ERR("routines called too deep"); return; }
    f = &z->frames[z->fp++];
    f->pc = z->pc;
    f->nlocals = (unsigned char)n;
    f->argc = (unsigned char)argc;
    f->store = (short)store;
    f->sp = (unsigned short)z->sp;
    a++;
    for(i = 0; i < n; i++) {
        f->locals[i] = (unsigned short)(z->version <= 4 ? rw(z, a) : 0);
        if(z->version <= 4) a += 2;
    }
    for(i = 0; i < (unsigned)argc && i < n; i++) f->locals[i] = (unsigned short)args[i];
    z->pc = a;
}

static void ret(struct zm *z, unsigned v) {
    struct zframe *f;
    if(!z->fp) { ERR("a return from the main routine"); return; }
    f = &z->frames[--z->fp];
    z->sp = f->sp;
    z->pc = f->pc;
    if(f->store >= 0) set_var(z, (unsigned)f->store, v);
}

static void branch(struct zm *z, int cond) {
    unsigned b = rb(z, z->pc++);
    int off;
    if(b & 0x40) off = (int)(b & 63);
    else {
        off = (int)((b & 63) << 8 | rb(z, z->pc++));
        if(off & 0x2000) off -= 0x4000;
    }
    if(!(b & 0x80) != !cond) return;
    if(off == 0 || off == 1) ret(z, (unsigned)off);
    else z->pc = (unsigned)((int)z->pc + off - 2);
}

static void store(struct zm *z, unsigned v) {
    set_var(z, rb(z, z->pc++), v);
}

/**** the generator (15, random) ****/

static unsigned next_random(struct zm *z) {
    unsigned x = z->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return z->rng = x ? x : 0x2545F491u;
}

/**** saving (Quetzal 1.4) ****/

static void put32(unsigned char *p, unsigned v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }

static unsigned get32(const unsigned char *p) { return (unsigned)p[0] << 24 | (unsigned)p[1] << 16 | (unsigned)p[2] << 8 | p[3]; }

/* the whole state as a Quetzal file into a buffer of the machine's; pc: the save's branch or store byte */
static unsigned char *quetzal(struct zm *z, unsigned pc, unsigned *outlen) {
    unsigned cap = 64 + 2 * z->dyn_end + 16 + (ZM_FRAMES + 1) * 40 + 2 * ZM_STACK, at, i, start, f;
    unsigned char *b = malloc(cap);
    if(!b) return NULL;
    memcpy(b, "FORM\0\0\0\0IFZS", 12);
    at = 12;
    memcpy(b + at, "IFhd", 4); put32(b + at + 4, 13); at += 8;
    b[at++] = z->orig[2]; b[at++] = z->orig[3];
    memcpy(b + at, z->orig + 0x12, 6); at += 6;
    b[at++] = z->orig[0x1C]; b[at++] = z->orig[0x1D];
    b[at++] = (unsigned char)(pc >> 16); b[at++] = (unsigned char)(pc >> 8); b[at++] = (unsigned char)pc;
    b[at++] = 0;                                        /* the pad byte */
    memcpy(b + at, "CMem", 4); start = at + 8; at = start;
    for(i = 0; i < z->dyn_end;) {
        unsigned char x = (unsigned char)(z->mem[i] ^ z->orig[i]);
        if(x) { b[at++] = x; i++; continue; }
        {
            unsigned run = 0;
            while(i < z->dyn_end && !(z->mem[i] ^ z->orig[i]) && run < 256) { run++; i++; }
            if(i >= z->dyn_end) break;                  /* trailing zeros left out */
            b[at++] = 0; b[at++] = (unsigned char)(run - 1);
        }
    }
    put32(b + start - 4, at - start);
    if((at - start) & 1) b[at++] = 0;
    memcpy(b + at, "Stks", 4); start = at + 8; at = start;
    for(f = 0; f <= z->fp; f++) {                       /* the dummy frame, then each routine's */
        const struct zframe *fr = f ? &z->frames[f - 1] : NULL;
        unsigned lo = fr ? fr->sp : 0, hi = f < z->fp ? z->frames[f].sp : z->sp, k;
        unsigned rpc = fr ? fr->pc : 0;
        b[at++] = (unsigned char)(rpc >> 16); b[at++] = (unsigned char)(rpc >> 8); b[at++] = (unsigned char)rpc;
        b[at++] = (unsigned char)((fr ? fr->nlocals : 0) | (fr && fr->store < 0 ? 0x10 : 0));
        b[at++] = (unsigned char)(fr && fr->store >= 0 ? fr->store : 0);
        b[at++] = (unsigned char)(fr ? (1u << fr->argc) - 1 : 0);
        b[at++] = (unsigned char)((hi - lo) >> 8); b[at++] = (unsigned char)(hi - lo);
        for(k = 0; fr && k < fr->nlocals; k++) { b[at++] = (unsigned char)(fr->locals[k] >> 8); b[at++] = (unsigned char)fr->locals[k]; }
        for(k = lo; k < hi; k++) { b[at++] = (unsigned char)(z->stack[k] >> 8); b[at++] = (unsigned char)z->stack[k]; }
    }
    put32(b + start - 4, at - start);
    if((at - start) & 1) b[at++] = 0;
    put32(b + 4, at - 8);
    *outlen = at;
    return b;
}

/* a Quetzal file read back: 1 and the machine in its state, or 0 and nothing changed */
static int unquetzal(struct zm *z, const unsigned char *d, unsigned n, unsigned *pc_out) {
    unsigned at = 12, form, pc = 0, have_hd = 0, have_mem = 0, have_stks = 0;
    unsigned char *mem;
    static unsigned short stack[ZM_STACK];
    static struct zframe frames[ZM_FRAMES];
    unsigned sp = 0, fp = 0;
    if(n < 12 || memcmp(d, "FORM", 4) || memcmp(d + 8, "IFZS", 4)) return 0;
    form = get32(d + 4);
    if(form + 8 < n) n = form + 8;
    mem = malloc(z->dyn_end);
    if(!mem) return 0;
    memcpy(mem, z->orig, z->dyn_end);
    while(at + 8 <= n) {
        unsigned len = get32(d + at + 4);
        const unsigned char *c = d + at + 8;
        if(len > n - at - 8) break;
        if(!memcmp(d + at, "IFhd", 4)) {
            if(len < 13 || memcmp(c, z->orig + 2, 2) || memcmp(c + 2, z->orig + 0x12, 6) || memcmp(c + 8, z->orig + 0x1C, 2))
                goto fail;                              /* another story's, or another release's */
            pc = (unsigned)c[10] << 16 | (unsigned)c[11] << 8 | c[12];
            have_hd = 1;
        } else if(!memcmp(d + at, "UMem", 4)) {
            if(len != z->dyn_end) goto fail;
            memcpy(mem, c, len);
            have_mem = 1;
        } else if(!memcmp(d + at, "CMem", 4)) {
            unsigned i = 0, j;
            for(j = 0; j < len; j++) {
                if(c[j]) { if(i >= z->dyn_end) goto fail; mem[i++] ^= c[j]; }
                else {
                    if(j + 1 >= len) goto fail;
                    i += 1u + c[++j];
                    if(i > z->dyn_end) goto fail;
                }
            }
            have_mem = 1;
        } else if(!memcmp(d + at, "Stks", 4)) {
            unsigned j = 0, first = 1;
            while(j < len) {
                unsigned nl, argmask, ev, k, flags;
                struct zframe *f = NULL;
                if(j + 8 > len) goto fail;
                flags = c[j + 3];
                nl = flags & 15;
                argmask = c[j + 5];
                ev = (unsigned)c[j + 6] << 8 | c[j + 7];
                if(j + 8 + 2 * (nl + ev) > len) goto fail;
                if(!first) {
                    if(fp >= ZM_FRAMES) goto fail;
                    f = &frames[fp++];
                    f->pc = (unsigned)c[j] << 16 | (unsigned)c[j + 1] << 8 | c[j + 2];
                    f->nlocals = (unsigned char)nl;
                    f->store = (short)(flags & 0x10 ? -1 : c[j + 4]);
                    for(f->argc = 0; argmask & 1; argmask >>= 1) f->argc++;
                    f->sp = (unsigned short)sp;
                    for(k = 0; k < nl; k++) f->locals[k] = (unsigned short)(c[j + 8 + 2 * k] << 8 | c[j + 9 + 2 * k]);
                } else if(nl) goto fail;
                j += 8 + 2 * nl;
                if(sp + ev > ZM_STACK) goto fail;
                for(k = 0; k < ev; k++, j += 2) stack[sp++] = (unsigned short)(c[j] << 8 | c[j + 1]);
                first = 0;
            }
            have_stks = 1;
        }
        at += 8 + len + (len & 1);
    }
    if(!have_hd || !have_mem || !have_stks || pc >= z->size) goto fail;
    {
        unsigned keep = z->mem[0x11] & 3;
        memcpy(z->mem, mem, z->dyn_end);
        z->mem[0x11] = (unsigned char)((z->mem[0x11] & ~3u) | keep);
    }
    memcpy(z->stack, stack, sp * sizeof(*stack));
    memcpy(z->frames, frames, fp * sizeof(*frames));
    z->sp = sp;
    z->fp = fp;
    set_header(z);
    free(mem);
    *pc_out = pc;
    return 1;
fail:
    free(mem);
    return 0;
}

const unsigned char *zm_save_data(struct zm *z, unsigned *len) {
    *len = z->save_len;
    return z->save_buf;
}

/* a save or restore's outcome where its instruction wants it: a branch (versions 1 to 3) or a store */
static void outcome(struct zm *z, unsigned v) {
    if(z->version <= 3) branch(z, v != 0);
    else store(z, v);
}

void zm_saved(struct zm *z, int ok) {
    if(z->state != ZM_SAVE) return;
    free(z->save_buf);
    z->save_buf = NULL;
    z->save_len = 0;
    z->state = ZM_RUNNING;
    z->pc = z->save_branch_pc;
    outcome(z, ok ? 1 : 0);
}

void zm_restore(struct zm *z, const unsigned char *data, unsigned n) {
    unsigned pc;
    if(z->state != ZM_RESTORE) return;
    z->state = ZM_RUNNING;
    if(data && n && unquetzal(z, data, n, &pc)) {
        z->pc = pc;                                     /* at the save's branch or store: it succeeded, with 2 */
        outcome(z, 2);
        return;
    }
    z->pc = z->save_branch_pc;
    outcome(z, 0);
}

/**** the undo states (15, save_undo) ****/

static void save_undo(struct zm *z) {
    struct zundo *u = &z->undo[z->undo_next];
    if(!u->dyn) u->dyn = malloc(z->dyn_end);
    if(!u->dyn) { store(z, (unsigned)-1 & 0xFFFF); return; }
    memcpy(u->dyn, z->mem, z->dyn_end);
    memcpy(u->stack, z->stack, z->sp * sizeof(*z->stack));
    memcpy(u->frames, z->frames, z->fp * sizeof(*z->frames));
    u->sp = z->sp;
    u->fp = z->fp;
    u->pc = z->pc;                                      /* its store byte */
    u->used = 1;
    z->undo_next = (z->undo_next + 1) % ZM_UNDO;
    store(z, 1);
}

static void restore_undo(struct zm *z) {
    int i = (z->undo_next + ZM_UNDO - 1) % ZM_UNDO;
    struct zundo *u = &z->undo[i];
    unsigned keep;
    if(!u->used) { store(z, 0); return; }
    keep = z->mem[0x11] & 3;
    memcpy(z->mem, u->dyn, z->dyn_end);
    z->mem[0x11] = (unsigned char)((z->mem[0x11] & ~3u) | keep);
    memcpy(z->stack, u->stack, u->sp * sizeof(*z->stack));
    memcpy(z->frames, u->frames, u->fp * sizeof(*z->frames));
    z->sp = u->sp;
    z->fp = u->fp;
    z->pc = u->pc;
    u->used = 0;
    z->undo_next = i;
    set_header(z);
    store(z, 2);
}

/**** the status line (8.2) ****/

void zm_status_line(struct zm *z) {
    char left[ZM_CAPTURE + 1], right[48];
    unsigned room;
    int a, b, n;
    if(z->version > 3) return;
    room = rw(z, z->globals);
    a = (short)rw(z, z->globals + 2);
    b = (short)rw(z, z->globals + 4);
    z->capture = left;                                  /* the room's name, printed into the line */
    z->cap_n = 0;
    if(room && z->state != ZM_ERROR) print_obj(z, room);
    left[z->cap_n] = 0;
    z->capture = NULL;
    if(z->version == 3 && (z->mem[1] & 2)) {
        n = a % 12 == 0 ? 12 : a % 12;
        snprintf(right, sizeof(right), "Time: %d:%02d %s", n, b, a < 12 ? "AM" : "PM");
    } else snprintf(right, sizeof(right), "Score: %d  Moves: %d", a, b);
    scr_status(z->scr, left, right);
}

/**** input (section 10) ****/

static void begin_read(struct zm *z, unsigned text, unsigned parse) {
    z->text_buf = text;
    z->parse_buf = parse;
    z->read_store = z->version >= 5 ? (int)rb(z, z->pc++) : -1;
    if(z->version <= 3) zm_status_line(z);
    z->scr->ilen = z->scr->icur = 0;
    z->scr->reading = 1;
    z->state = ZM_LINE;
}

/* UTF-8 to a code point (the screen's reader) */
static unsigned utf8_next(const char **p) {
    const unsigned char *u = (const unsigned char *)*p;
    if(u[0] < 0x80) { *p += 1; return u[0]; }
    if((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80) { *p += 2; return (unsigned)(u[0] & 31) << 6 | (u[1] & 63); }
    if((u[0] & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80) {
        *p += 3;
        return (unsigned)(u[0] & 15) << 12 | (unsigned)(u[1] & 63) << 6 | (u[2] & 63);
    }
    *p += 1;
    return '?';
}

void zm_line(struct zm *z, const char *utf8, int terminator) {
    unsigned char zs[256];
    int n = 0, max, i;
    const char *p = utf8;
    if(z->state != ZM_LINE) return;
    z->state = ZM_RUNNING;
    z->scr->reading = 0;
    z->scr->ilen = z->scr->icur = 0;
    max = z->version >= 5 ? (int)rb(z, z->text_buf) : (int)rb(z, z->text_buf) - 1;
    if(max > 255) max = 255;
    while(*p && n < max) {
        unsigned cp = utf8_next(&p);
        int c;
        scr_put(z->scr, cp);                            /* the echo (10.7.1) */
        if(cp >= 'A' && cp <= 'Z') cp += 32;
        c = zm_unicode_to_zscii(z, cp);
        zs[n++] = (unsigned char)(c ? c : '?');
    }
    if(terminator == ZK_RETURN || terminator == 0) scr_put(z->scr, 10);
    if(z->version >= 5) {
        for(i = 0; i < n; i++) wb(z, z->text_buf + 2 + (unsigned)i, zs[i]);
        wb(z, z->text_buf + 1, (unsigned)n);
    } else {
        for(i = 0; i < n; i++) wb(z, z->text_buf + 1 + (unsigned)i, zs[i]);
        wb(z, z->text_buf + 1 + (unsigned)n, 0);
    }
    if(z->parse_buf) tokenise(z, z->text_buf, z->parse_buf, 0, 0);
    if(z->read_store >= 0) set_var(z, (unsigned)z->read_store, terminator ? (unsigned)terminator : ZK_RETURN);
}

void zm_key(struct zm *z, int zscii) {
    if(z->state != ZM_KEY) return;
    z->state = ZM_RUNNING;
    set_var(z, (unsigned)z->read_store, (unsigned)zscii & 0x3FF);
}

/**** the instructions (sections 4, 14, 15) ****/

static unsigned verify_sum(struct zm *z) {
    unsigned sum = 0, a;
    for(a = 0x40; a < z->size; a++) sum += a < z->dyn_end ? z->orig[a] : z->mem[a];
    return sum & 0xFFFF;
}

static void print_table(struct zm *z, unsigned text, unsigned width, unsigned height, unsigned skip) {
    unsigned r, c, at = text;
    int row = z->scr->uy + 1, col = z->scr->ux + 1;
    for(r = 0; r < height && z->state != ZM_ERROR; r++) {
        if(r) {
            if(z->scr->window) scr_cursor(z->scr, row + (int)r, col);
            else out_zscii(z, 13);
        }
        for(c = 0; c < width; c++) out_zscii(z, rb(z, at++));
        at += skip;
    }
}

static void op2(struct zm *z, unsigned op, const unsigned *a, int n) {
    unsigned x = a[0], y = a[1], len;
    switch(op) {
    case 1: { int i, t = 0; for(i = 1; i < n; i++) if(a[i] == x) t = 1; branch(z, n > 1 && t); break; }
    case 2: branch(z, (short)x < (short)y); break;
    case 3: branch(z, (short)x > (short)y); break;
    case 4: { unsigned v = (get_var_ind(z, x) - 1) & 0xFFFF; set_var_ind(z, x, v); branch(z, (short)v < (short)y); break; }
    case 5: { unsigned v = (get_var_ind(z, x) + 1) & 0xFFFF; set_var_ind(z, x, v); branch(z, (short)v > (short)y); break; }
    case 6: branch(z, x ? rel(z, x, 0) == y : 0); break;
    case 7: branch(z, (x & y) == y); break;
    case 8: store(z, x | y); break;
    case 9: store(z, x & y); break;
    case 10: branch(z, x ? attr(z, x, y, -1) : 0); break;
    case 11: if(x) attr(z, x, y, 1); break;
    case 12: if(x) attr(z, x, y, 0); break;
    case 13: set_var_ind(z, x, y); break;
    case 14:                                            /* insert_obj */
        if(!x || !y) { ERR("insert_obj with object 0"); break; }
        remove_obj(z, x);
        set_rel(z, x, 1, rel(z, y, 2));
        set_rel(z, y, 2, x);
        set_rel(z, x, 0, y);
        break;
    case 15: store(z, rw(z, (x + 2 * y) & 0xFFFF)); break;
    case 16: store(z, rb(z, (x + y) & 0xFFFF)); break;
    case 17: {                                          /* get_prop */
        unsigned d = x ? find_prop(z, x, y, &len) : 0;
        if(d) store(z, len == 1 ? rb(z, d) : rw(z, d));
        else store(z, rw(z, z->objects + 2 * (y - 1)));
        break;
    }
    case 18: store(z, x ? find_prop(z, x, y, &len) : 0); break;
    case 19: {                                          /* get_next_prop */
        unsigned d, l, num;
        if(!x) { store(z, 0); break; }
        if(!y) { d = first_prop(z, x); num = d ? prop_at(z, d, &l, &d) : 0; store(z, num); break; }
        d = find_prop(z, x, y, &len);
        if(!d) { ERR("get_next_prop of property %u, which object %u lacks", y, x); break; }
        num = prop_at(z, d + len, &l, &d);
        store(z, num);
        break;
    }
    case 20: store(z, x + y); break;
    case 21: store(z, x - y); break;
    case 22: store(z, (unsigned)((short)x * (short)y)); break;
    case 23: if(!y) { ERR("division by zero"); break; } store(z, (unsigned)((short)x / (short)y)); break;
    case 24: if(!y) { ERR("division by zero"); break; } store(z, (unsigned)((short)x % (short)y)); break;
    case 25: case 26:                                   /* call_2s, call_2n */
        if(z->version < 4 || (op == 26 && z->version < 5)) goto bad;
        call(z, x, a + 1, 1, op == 25 ? (int)rb(z, z->pc++) : -1);
        break;
    case 27: if(z->version < 5) goto bad; scr_colour(z->scr, (int)x, (int)y); break;
    case 28:                                            /* throw */
        if(z->version < 5) goto bad;
        if(y > z->fp || y == 0) { ERR("throw to frame %u", y); break; }
        z->fp = y;
        ret(z, x);
        break;
    default:
    bad:
        ERR("2OP opcode %u is not one of version %d's", op, z->version);
    }
}

static void op1(struct zm *z, unsigned op, unsigned x) {
    unsigned v;
    switch(op) {
    case 0: branch(z, x == 0); break;
    case 1: v = x ? rel(z, x, 1) : 0; store(z, v); branch(z, v != 0); break;
    case 2: v = x ? rel(z, x, 2) : 0; store(z, v); branch(z, v != 0); break;
    case 3: store(z, x ? rel(z, x, 0) : 0); break;
    case 4: store(z, prop_len(z, x)); break;
    case 5: set_var_ind(z, x, get_var_ind(z, x) + 1); break;
    case 6: set_var_ind(z, x, get_var_ind(z, x) - 1); break;
    case 7: decode(z, x, 0); break;
    case 8: if(z->version < 4) goto bad; call(z, x, NULL, 0, (int)rb(z, z->pc++)); break;
    case 9: if(x) remove_obj(z, x); break;
    case 10: if(x) print_obj(z, x); break;
    case 11: ret(z, x); break;
    case 12: z->pc = (unsigned)((int)z->pc + (short)x - 2); break;
    case 13: decode(z, unpack(z, x, 1), 0); break;
    case 14: store(z, get_var_ind(z, x)); break;
    case 15:
        if(z->version <= 4) store(z, ~x & 0xFFFF);
        else call(z, x, NULL, 0, -1);
        break;
    default:
    bad:
        ERR("1OP opcode %u is not one of version %d's", op, z->version);
    }
}

static void op0(struct zm *z, unsigned op) {
    switch(op) {
    case 0: ret(z, 1); break;
    case 1: ret(z, 0); break;
    case 2: z->pc = decode(z, z->pc, 0); break;
    case 3: z->pc = decode(z, z->pc, 0); out_zscii(z, 13); ret(z, 1); break;
    case 4: break;
    case 5: case 6:                                     /* save, restore: versions 1 to 4 */
        if(z->version >= 5) goto bad;
        z->save_branch_pc = z->pc;
        if(op == 5) {
            free(z->save_buf);
            z->save_buf = quetzal(z, z->pc, &z->save_len);
            if(!z->save_buf) { outcome(z, 0); break; }
            z->state = ZM_SAVE;
        } else z->state = ZM_RESTORE;
        break;
    case 7: zm_restart(z); break;
    case 8: ret(z, pop(z)); break;
    case 9:
        if(z->version >= 5) store(z, z->fp);            /* catch */
        else pop(z);
        break;
    case 10: z->state = ZM_QUIT; break;
    case 11: out_zscii(z, 13); break;
    case 12: if(z->version == 3) zm_status_line(z); break;
    case 13: branch(z, verify_sum(z) == ((unsigned)z->orig[0x1C] << 8 | z->orig[0x1D])); break;
    case 15: branch(z, 1); break;
    default:
    bad:
        ERR("0OP opcode %u is not one of version %d's", op, z->version);
    }
}

static void opv(struct zm *z, unsigned op, const unsigned *a, int n) {
    unsigned x = a[0], y = a[1], w = a[2], len, d;
    switch(op) {
    case 0: call(z, x, a + 1, n - 1, (int)rb(z, z->pc++)); break;
    case 1: ww(z, (x + 2 * y) & 0xFFFF, w); break;
    case 2: wb(z, (x + y) & 0xFFFF, w); break;
    case 3:                                             /* put_prop */
        d = x ? find_prop(z, x, y, &len) : 0;
        if(!d) { ERR("put_prop of property %u, which object %u lacks", y, x); break; }
        if(len == 1) wb(z, d, w); else ww(z, d, w);
        break;
    case 4: begin_read(z, x, n > 1 ? y : 0); break;
    case 5: out_zscii(z, x & 0x3FF); break;
    case 6: { char b[8]; snprintf(b, sizeof(b), "%d", (short)x); out_str(z, b); break; }
    case 7: {                                           /* random */
        short r = (short)x;
        if(r > 0) {
            unsigned v;
            if(z->rng_seq_max) { v = z->rng_seq++ % z->rng_seq_max; v = v % (unsigned)r + 1; }
            else v = next_random(z) % (unsigned)r + 1;
            store(z, v);
        } else {
            if(r < 0 && -r < 1000) { z->rng_seq_max = (unsigned)-r; z->rng_seq = 0; }
            else { z->rng_seq_max = 0; z->rng = r ? (unsigned)-r * 2654435761u : z->rng ^ (unsigned)z->steps * 40503u; if(!z->rng) z->rng = 1; }
            store(z, 0);
        }
        break;
    }
    case 8: push(z, x); break;
    case 9: { unsigned v = pop(z); set_var_ind(z, x, v); break; }
    case 10: scr_split(z->scr, (int)x); break;
    case 11: scr_set_window(z->scr, (int)x); break;
    case 12: case 26:                                   /* call_vs2, call_vn2 */
        call(z, x, a + 1, n - 1, op == 12 ? (int)rb(z, z->pc++) : -1);
        break;
    case 13: scr_erase(z->scr, (short)x); break;
    case 14: if(x == 1) scr_erase_line(z->scr); break;
    case 15: if((short)x > 0) scr_cursor(z->scr, (int)x, (int)y); break;
    case 16: ww(z, x, (unsigned)z->scr->uy + 1); ww(z, x + 2, (unsigned)z->scr->ux + 1); break;
    case 17: scr_style(z->scr, (int)x); break;
    case 18: z->scr->buffered = x != 0; break;
    case 19: {                                          /* output_stream */
        short s = (short)x;
        if(s == 1) z->screen_on = 1;
        else if(s == -1) z->screen_on = 0;
        else if(s == 2) z->mem[0x11] |= 1;
        else if(s == -2) z->mem[0x11] &= ~1u;
        else if(s == 3) {
            if(z->s3_depth >= ZM_STREAM3) { ERR("output stream 3 nested too deep"); break; }
            z->s3_table[z->s3_depth] = y;
            z->s3_len[z->s3_depth++] = 0;
        } else if(s == -3 && z->s3_depth) {
            z->s3_depth--;
            ww(z, z->s3_table[z->s3_depth], z->s3_len[z->s3_depth]);
        }
        break;
    }
    case 20: case 21: break;                            /* input_stream, sound_effect */
    case 22:                                            /* read_char */
        z->read_store = (int)rb(z, z->pc++);
        z->state = ZM_KEY;
        break;
    case 23: {                                          /* scan_table */
        unsigned form = n > 3 ? a[3] : 0x82, fl = form & 0x7F, i, at = y, found = 0;
        for(i = 0; i < w && z->state != ZM_ERROR; i++, at += fl) {
            unsigned v = form & 0x80 ? rw(z, at) : rb(z, at);
            if(v == x) { found = at; break; }
            if(!fl) break;
        }
        store(z, found);
        branch(z, found != 0);
        break;
    }
    case 24: store(z, ~x & 0xFFFF); break;
    case 25: call(z, x, a + 1, n - 1, -1); break;
    case 27: tokenise(z, x, y, n > 2 ? w : 0, n > 3 && a[3]); break;
    case 28: {                                          /* encode_text */
        unsigned char zs[16];
        unsigned short out[3];
        unsigned i;
        int k = 0;
        for(i = 0; i < y && k < 16; i++) zs[k++] = (unsigned char)rb(z, x + w + i);
        encode(z, zs, k, out);
        for(i = 0; i < (z->version <= 3 ? 2u : 3u); i++) ww(z, a[3] + 2 * i, out[i]);
        break;
    }
    case 29: {                                          /* copy_table */
        short size = (short)w;
        unsigned i, cnt = (unsigned)(size < 0 ? -size : size);
        if(!y) { for(i = 0; i < cnt; i++) wb(z, x + i, 0); break; }
        if(size < 0 || x > y) { for(i = 0; i < cnt; i++) wb(z, y + i, rb(z, x + i)); }
        else for(i = cnt; i-- > 0;) wb(z, y + i, rb(z, x + i));
        break;
    }
    case 30: print_table(z, x, y, n > 2 ? w : 1, n > 3 ? a[3] : 0); break;
    case 31: branch(z, z->fp && x <= z->frames[z->fp - 1].argc); break;
    default:
        ERR("VAR opcode %u is not one of version %d's", op, z->version);
    }
}

static void opx(struct zm *z, unsigned op, const unsigned *a, int n) {
    unsigned x = a[0];
    switch(op) {
    case 0: case 1:                                     /* save, restore */
        if(n > 0) { store(z, 0); break; }               /* a table's: not here */
        z->save_branch_pc = z->pc;
        if(op == 0) {
            free(z->save_buf);
            z->save_buf = quetzal(z, z->pc, &z->save_len);
            if(!z->save_buf) { store(z, 0); break; }
            z->state = ZM_SAVE;
        } else z->state = ZM_RESTORE;
        break;
    case 2: {                                           /* log_shift */
        short p = (short)a[1];
        store(z, p >= 0 ? (x << (p > 15 ? 16 : p)) & 0xFFFF : x >> (-p > 15 ? 16 : -p));
        break;
    }
    case 3: {                                           /* art_shift */
        short p = (short)a[1], v = (short)x;
        store(z, (unsigned)(p >= 0 ? (short)(v * (1 << (p > 15 ? 15 : p))) : (short)(v >> (-p > 15 ? 15 : -p))));
        break;
    }
    case 4: store(z, x == 1 || x == 4 ? 1 : 0); break;  /* set_font */
    case 9: save_undo(z); break;
    case 10: restore_undo(z); break;
    case 11: out_unicode(z, x); break;
    case 12: store(z, x >= 32 && x < 0x100 ? 1 : zm_unicode_to_zscii(z, x) ? 1 : 0); break;
    case 13: break;                                     /* set_true_colour */
    default:
        ERR("EXT opcode %u is not supported", op);
    }
}

static int operand_types(struct zm *z, unsigned types, unsigned *a, int n) {
    int i;
    for(i = 0; i < 4; i++) {
        unsigned t = (types >> (6 - 2 * i)) & 3;
        if(t == 3) break;
        a[n++] = t == 0 ? (z->pc += 2, rw(z, z->pc - 2)) : t == 1 ? rb(z, z->pc++) : get_var(z, rb(z, z->pc++));
    }
    return n;
}

static void step(struct zm *z) {
    unsigned b = rb(z, z->pc++), a[8] = { 0 };
    int n = 0;
    z->steps++;
    if(b == 0xBE && z->version >= 5) {
        unsigned op = rb(z, z->pc++);
        n = operand_types(z, rb(z, z->pc++), a, 0);
        opx(z, op, a, n);
    } else if(b >= 0xC0) {
        unsigned op = b & 31, types = rb(z, z->pc++), types2 = 0xFF;
        if((b & 0x20) && (op == 12 || op == 26)) types2 = rb(z, z->pc++);
        n = operand_types(z, types, a, 0);
        if(types2 != 0xFF && n == 4) n = operand_types(z, types2, a, n);
        if(b & 0x20) opv(z, op, a, n);
        else op2(z, op, a, n);
    } else if(b >= 0x80) {
        unsigned t = (b >> 4) & 3;
        if(t == 3) op0(z, b & 15);
        else {
            unsigned x = t == 0 ? (z->pc += 2, rw(z, z->pc - 2)) : t == 1 ? rb(z, z->pc++) : get_var(z, rb(z, z->pc++));
            op1(z, b & 15, x);
        }
    } else {
        unsigned p = rb(z, z->pc++), q = rb(z, z->pc++);
        a[0] = b & 0x40 ? get_var(z, p) : p;
        a[1] = b & 0x20 ? get_var(z, q) : q;
        op2(z, b & 31, a, 2);
    }
}

int zm_run(struct zm *z, unsigned long budget) {
    while(z->state == ZM_RUNNING && budget--) step(z);
    return z->state;
}
