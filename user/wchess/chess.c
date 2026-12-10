/*
SurfOS user program: wchess
--------------------
File: chess.c   Date: 12/10/26
--------------------
Chess's rules (chess.h). Moves are made in place and taken back from what make() kept, which is
how the computer searches too. A move is generated without regard to check and refused at make()
when it leaves the mover's king attacked: simpler than generating only legal moves, and the
perft counts (the leaves of the move tree to a depth, which every chess program's move
generator is checked against) say it is right. Each position has a Zobrist key, 64 random bits
for each piece on each square, the side to move, the castling rights and the en passant file,
XORed together and kept up to date by make() (Zobrist, "A New Hashing Method with Application
for Game Playing", 1970); two 32-bit words here, since a 32-bit SurfOS has no cheap 64-bit type.
Sources: the Laws of Chess (FIDE Handbook, E.01: castling, en passant, promotion, the 50-move
and repetition draws, and dead positions); standard algebraic notation and FEN as the Portable
Game Notation standard (Steven Edwards, 1994) defines them; the 0x88 board is a long-known
layout. Written for SurfOS.
*/
#include <string.h>
#include "chess.h"

static unsigned zk[2][16][128], zk2[2][16][128];    /* [word][piece][square] */
static unsigned z_side[2], z_castle[2][16], z_ep[2][8];
static int ready;

static unsigned xs(unsigned *r) {
    unsigned x = *r;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *r = x;
}

void chess_init(void) {
    unsigned r = 0x5EA0C0DEu;
    int w, p, s;
    if(ready) return;
    for(p = 0; p < 16; p++) for(s = 0; s < 128; s++) { zk[0][p][s] = xs(&r); zk2[0][p][s] = xs(&r); }
    for(w = 0; w < 2; w++) {
        z_side[w] = xs(&r);
        for(p = 0; p < 16; p++) z_castle[w][p] = xs(&r);
        for(p = 0; p < 8; p++) z_ep[w][p] = xs(&r);
    }
    ready = 1;
}

#define PK(p, s) zk[0][p][s]
#define PK2(p, s) zk2[0][p][s]

static void rehash(struct cpos *p) {
    int s;
    p->hash = p->hash2 = 0;
    for(s = 0; s < 128; s++) if(CH_ON(s) && p->sq[s]) { p->hash ^= PK(p->sq[s], s); p->hash2 ^= PK2(p->sq[s], s); }
    if(p->side) { p->hash ^= z_side[0]; p->hash2 ^= z_side[1]; }
    p->hash ^= z_castle[0][p->castle]; p->hash2 ^= z_castle[1][p->castle];
    if(p->ep >= 0) { p->hash ^= z_ep[0][CH_FILE(p->ep)]; p->hash2 ^= z_ep[1][CH_FILE(p->ep)]; }
}

void chess_start(struct cpos *p) {
    chess_fen(p, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

static int kind_of(char c) {
    switch(c | 0x20) {
    case 'p': return CH_PAWN; case 'n': return CH_KNIGHT; case 'b': return CH_BISHOP;
    case 'r': return CH_ROOK; case 'q': return CH_QUEEN; case 'k': return CH_KING;
    }
    return 0;
}

static const char letters[] = ".PNBRQK";

int chess_fen(struct cpos *p, const char *f) {
    struct cpos t;
    int rank = 7, file = 0, kings[2] = { 0, 0 }, s;
    chess_init();
    memset(&t, 0, sizeof(t));
    t.ep = -1;
    for(; *f && *f != ' '; f++) {
        if(*f == '/') { if(file != 8 || rank == 0) return 0; rank--; file = 0; continue; }
        if(*f >= '1' && *f <= '8') { file += *f - '0'; if(file > 8) return 0; continue; }
        if(!kind_of(*f) || file > 7) return 0;
        s = CH_SQ(file, rank);
        t.sq[s] = (unsigned char)(kind_of(*f) | (*f >= 'a' ? CH_BLACK : 0));
        if(CH_KIND(t.sq[s]) == CH_KING) { kings[*f >= 'a']++; t.king[*f >= 'a'] = s; }
        if(CH_KIND(t.sq[s]) == CH_PAWN && (rank == 0 || rank == 7)) return 0;
        file++;
    }
    if(rank != 0 || file != 8 || kings[0] != 1 || kings[1] != 1 || *f != ' ') return 0;
    f++;
    if(*f == 'w') t.side = CH_WHITE; else if(*f == 'b') t.side = CH_BLACK; else return 0;
    f++;
    if(*f++ != ' ') return 0;
    if(*f == '-') f++;
    else for(; *f && *f != ' '; f++) {
        switch(*f) {
        case 'K': t.castle |= CH_WK; break; case 'Q': t.castle |= CH_WQ; break;
        case 'k': t.castle |= CH_BK; break; case 'q': t.castle |= CH_BQ; break;
        default: return 0;
        }
    }
    /* rights the pieces cannot have are dropped */
    if(t.sq[4] != CH_KING) t.castle &= ~(CH_WK | CH_WQ);
    if(t.sq[7] != CH_ROOK) t.castle &= ~CH_WK;
    if(t.sq[0] != CH_ROOK) t.castle &= ~CH_WQ;
    if(t.sq[116] != (CH_KING | CH_BLACK)) t.castle &= ~(CH_BK | CH_BQ);
    if(t.sq[119] != (CH_ROOK | CH_BLACK)) t.castle &= ~CH_BK;
    if(t.sq[112] != (CH_ROOK | CH_BLACK)) t.castle &= ~CH_BQ;
    if(*f == ' ') f++;
    if(*f >= 'a' && *f <= 'h' && (f[1] == '3' || f[1] == '6')) { t.ep = CH_SQ(*f - 'a', f[1] - '1'); f += 2; }
    else if(*f == '-') f++;
    t.fullmove = 1;
    if(*f == ' ') {
        f++;
        t.halfmove = 0;
        while(*f >= '0' && *f <= '9') t.halfmove = t.halfmove * 10 + *f++ - '0';
        if(*f == ' ') {
            f++;
            t.fullmove = 0;
            while(*f >= '0' && *f <= '9') t.fullmove = t.fullmove * 10 + *f++ - '0';
            if(t.fullmove < 1) t.fullmove = 1;
        }
    }
    if(chess_attacked(&t, t.king[!t.side], t.side)) return 0;     /* the side not to move cannot be in check */
    rehash(&t);
    *p = t;
    return 1;
}

void chess_to_fen(const struct cpos *p, char *out, int n) {
    char b[100];
    int r, f, k = 0, empty;
    for(r = 7; r >= 0; r--) {
        empty = 0;
        for(f = 0; f < 8; f++) {
            int pc = p->sq[CH_SQ(f, r)];
            if(!pc) { empty++; continue; }
            if(empty) { b[k++] = (char)('0' + empty); empty = 0; }
            b[k++] = (char)(letters[CH_KIND(pc)] | (CH_COLOR(pc) ? 0x20 : 0));
        }
        if(empty) b[k++] = (char)('0' + empty);
        if(r) b[k++] = '/';
    }
    b[k++] = ' ';
    b[k++] = p->side ? 'b' : 'w';
    b[k++] = ' ';
    if(!p->castle) b[k++] = '-';
    if(p->castle & CH_WK) b[k++] = 'K';
    if(p->castle & CH_WQ) b[k++] = 'Q';
    if(p->castle & CH_BK) b[k++] = 'k';
    if(p->castle & CH_BQ) b[k++] = 'q';
    b[k++] = ' ';
    if(p->ep < 0) b[k++] = '-';
    else { b[k++] = (char)('a' + CH_FILE(p->ep)); b[k++] = (char)('1' + CH_RANK(p->ep)); }
    b[k] = 0;
    {
        int i = 0, len;
        char *o = out;
        for(len = 0; b[len]; len++) {}
        for(i = 0; i < len && i < n - 1; i++) o[i] = b[i];
        o[i] = 0;
        /* the clocks */
        if(i < n - 12) {
            int hm = p->halfmove, fm = p->fullmove, j;
            char t[24];
            int tk = 0;
            t[tk++] = ' ';
            { char d[8]; int dk = 0; do { d[dk++] = (char)('0' + hm % 10); hm /= 10; } while(hm); while(dk) t[tk++] = d[--dk]; }
            t[tk++] = ' ';
            { char d[8]; int dk = 0; do { d[dk++] = (char)('0' + fm % 10); fm /= 10; } while(fm); while(dk) t[tk++] = d[--dk]; }
            for(j = 0; j < tk && i < n - 1; j++) o[i++] = t[j];
            o[i] = 0;
        }
    }
}

static const int knight_d[8] = { 33, 31, 18, 14, -33, -31, -18, -14 };
static const int king_d[8] = { 1, -1, 16, -16, 15, 17, -15, -17 };
static const int bishop_d[4] = { 15, 17, -15, -17 };
static const int rook_d[4] = { 1, -1, 16, -16 };

int chess_attacked(const struct cpos *p, int sq, int by) {
    int i, s, pc;
    /* pawns: a pawn of by attacks sq from one rank behind it, diagonally */
    int back = by == CH_WHITE ? -16 : 16;
    for(i = -1; i <= 1; i += 2) {
        s = sq + back + i;
        if(CH_ON(s) && p->sq[s] == (CH_PAWN | by)) return 1;
    }
    for(i = 0; i < 8; i++) {
        s = sq + knight_d[i];
        if(CH_ON(s) && p->sq[s] == (CH_KNIGHT | by)) return 1;
        s = sq + king_d[i];
        if(CH_ON(s) && p->sq[s] == (CH_KING | by)) return 1;
    }
    for(i = 0; i < 4; i++) {
        for(s = sq + bishop_d[i]; CH_ON(s); s += bishop_d[i]) {
            pc = p->sq[s];
            if(!pc) continue;
            if(CH_COLOR(pc) == by && (CH_KIND(pc) == CH_BISHOP || CH_KIND(pc) == CH_QUEEN)) return 1;
            break;
        }
        for(s = sq + rook_d[i]; CH_ON(s); s += rook_d[i]) {
            pc = p->sq[s];
            if(!pc) continue;
            if(CH_COLOR(pc) == by && (CH_KIND(pc) == CH_ROOK || CH_KIND(pc) == CH_QUEEN)) return 1;
            break;
        }
    }
    return 0;
}

int chess_in_check(const struct cpos *p) {
    return chess_attacked(p, p->king[p->side >> 3], p->side ^ CH_BLACK);
}

static int add(struct cmove *out, int n, int from, int to, int flags, int promo) {
    out[n].from = (unsigned char)from;
    out[n].to = (unsigned char)to;
    out[n].flags = (unsigned char)flags;
    out[n].promo = (unsigned char)promo;
    return n + 1;
}

static int add_pawn(struct cmove *out, int n, int from, int to, int flags, int captures) {
    int last = CH_RANK(to) == 7 || CH_RANK(to) == 0, k;
    if(!last) return captures && !(flags & CM_CAPTURE) ? n : add(out, n, from, to, flags, 0);
    for(k = CH_QUEEN; k >= CH_KNIGHT; k--) n = add(out, n, from, to, flags | CM_PROMO, k);
    return n;
}

int chess_pseudo(const struct cpos *p, struct cmove *out, int captures) {
    int n = 0, s, t, i, pc, them = p->side ^ CH_BLACK, fwd = p->side ? -16 : 16;
    int start_rank = p->side ? 6 : 1;
    for(s = 0; s < 128; s++) {
        if(!CH_ON(s)) { s += 7; continue; }
        pc = p->sq[s];
        if(!pc || CH_COLOR(pc) != p->side) continue;
        switch(CH_KIND(pc)) {
        case CH_PAWN:
            t = s + fwd;
            if(CH_ON(t) && !p->sq[t]) {
                n = add_pawn(out, n, s, t, 0, captures);
                if(!captures && CH_RANK(s) == start_rank && !p->sq[t + fwd]) n = add(out, n, s, t + fwd, CM_DOUBLE, 0);
            }
            for(i = -1; i <= 1; i += 2) {
                t = s + fwd + i;
                if(!CH_ON(t)) continue;
                if(p->sq[t] && CH_COLOR(p->sq[t]) == them) n = add_pawn(out, n, s, t, CM_CAPTURE, captures);
                else if(t == p->ep) n = add(out, n, s, t, CM_CAPTURE | CM_EP, 0);
            }
            break;
        case CH_KNIGHT: case CH_KING: {
            const int *d = CH_KIND(pc) == CH_KNIGHT ? knight_d : king_d;
            for(i = 0; i < 8; i++) {
                t = s + d[i];
                if(!CH_ON(t)) continue;
                if(!p->sq[t]) { if(!captures) n = add(out, n, s, t, 0, 0); }
                else if(CH_COLOR(p->sq[t]) == them) n = add(out, n, s, t, CM_CAPTURE, 0);
            }
            break;
        }
        default: {
            int k = CH_KIND(pc), dir;
            for(dir = 0; dir < 8; dir++) {
                int d;
                if(dir < 4) { if(k == CH_ROOK) continue; d = bishop_d[dir]; }
                else { if(k == CH_BISHOP) continue; d = rook_d[dir - 4]; }
                for(t = s + d; CH_ON(t); t += d) {
                    if(!p->sq[t]) { if(!captures) n = add(out, n, s, t, 0, 0); continue; }
                    if(CH_COLOR(p->sq[t]) == them) n = add(out, n, s, t, CM_CAPTURE, 0);
                    break;
                }
            }
        }
        }
    }
    /* castling: the king and the squares it crosses not attacked, those between empty */
    if(!captures) {
        int base = p->side ? 112 : 0, ks = p->side ? CH_BK : CH_WK, qs = p->side ? CH_BQ : CH_WQ;
        if((p->castle & ks) && !p->sq[base + 5] && !p->sq[base + 6] && !chess_attacked(p, base + 4, them) &&
           !chess_attacked(p, base + 5, them) && !chess_attacked(p, base + 6, them))
            n = add(out, n, base + 4, base + 6, CM_CASTLE, 0);
        if((p->castle & qs) && !p->sq[base + 3] && !p->sq[base + 2] && !p->sq[base + 1] &&
           !chess_attacked(p, base + 4, them) && !chess_attacked(p, base + 3, them) && !chess_attacked(p, base + 2, them))
            n = add(out, n, base + 4, base + 2, CM_CASTLE, 0);
    }
    return n;
}

static void put(struct cpos *p, int s, int pc) {
    if(p->sq[s]) { p->hash ^= PK(p->sq[s], s); p->hash2 ^= PK2(p->sq[s], s); }
    p->sq[s] = (unsigned char)pc;
    if(pc) { p->hash ^= PK(pc, s); p->hash2 ^= PK2(pc, s); }
}

/* the rights a move from or to a square takes away */
static int rights_lost(int s) {
    switch(s) {
    case 0: return CH_WQ; case 7: return CH_WK; case 4: return CH_WK | CH_WQ;
    case 112: return CH_BQ; case 119: return CH_BK; case 116: return CH_BK | CH_BQ;
    }
    return 0;
}

int chess_make(struct cpos *p, const struct cmove *m, struct cundo *u) {
    int pc = p->sq[m->from], us = p->side, cap_sq = m->to;
    u->m = *m;
    u->castle = p->castle;
    u->ep = p->ep;
    u->halfmove = p->halfmove;
    u->hash = p->hash;
    u->hash2 = p->hash2;
    if(m->flags & CM_EP) cap_sq = m->to + (us ? 16 : -16);
    u->captured = p->sq[cap_sq];
    if(m->flags & CM_EP) put(p, cap_sq, 0);
    put(p, m->to, m->flags & CM_PROMO ? (m->promo | us) : pc);
    put(p, m->from, 0);
    if(m->flags & CM_CASTLE) {                          /* the rook goes over the king */
        int base = us ? 112 : 0;
        if(CH_FILE(m->to) == 6) { put(p, base + 5, p->sq[base + 7]); put(p, base + 7, 0); }
        else { put(p, base + 3, p->sq[base]); put(p, base, 0); }
    }
    if(CH_KIND(pc) == CH_KING) p->king[us >> 3] = m->to;
    p->hash ^= z_castle[0][p->castle]; p->hash2 ^= z_castle[1][p->castle];
    p->castle &= ~(rights_lost(m->from) | rights_lost(m->to));
    p->hash ^= z_castle[0][p->castle]; p->hash2 ^= z_castle[1][p->castle];
    if(p->ep >= 0) { p->hash ^= z_ep[0][CH_FILE(p->ep)]; p->hash2 ^= z_ep[1][CH_FILE(p->ep)]; }
    p->ep = -1;
    if(m->flags & CM_DOUBLE) {
        p->ep = (m->from + m->to) / 2;
        p->hash ^= z_ep[0][CH_FILE(p->ep)]; p->hash2 ^= z_ep[1][CH_FILE(p->ep)];
    }
    p->halfmove = CH_KIND(pc) == CH_PAWN || u->captured ? 0 : p->halfmove + 1;
    if(us) p->fullmove++;
    p->side ^= CH_BLACK;
    p->hash ^= z_side[0]; p->hash2 ^= z_side[1];
    if(chess_attacked(p, p->king[us >> 3], p->side)) {  /* the mover's king left in check */
        chess_unmake(p, u);
        return 0;
    }
    return 1;
}

void chess_unmake(struct cpos *p, const struct cundo *u) {
    const struct cmove *m = &u->m;
    int us = p->side ^ CH_BLACK, pc = p->sq[m->to];
    p->side = us;
    if(m->flags & CM_PROMO) pc = CH_PAWN | us;
    p->sq[m->from] = (unsigned char)pc;
    p->sq[m->to] = 0;
    if(m->flags & CM_EP) p->sq[m->to + (us ? 16 : -16)] = u->captured;
    else p->sq[m->to] = u->captured;
    if(m->flags & CM_CASTLE) {
        int base = us ? 112 : 0;
        if(CH_FILE(m->to) == 6) { p->sq[base + 7] = p->sq[base + 5]; p->sq[base + 5] = 0; }
        else { p->sq[base] = p->sq[base + 3]; p->sq[base + 3] = 0; }
    }
    if(CH_KIND(pc) == CH_KING) p->king[us >> 3] = m->from;
    if(us) p->fullmove--;
    p->castle = u->castle;
    p->ep = u->ep;
    p->halfmove = u->halfmove;
    p->hash = u->hash;
    p->hash2 = u->hash2;
}

int chess_legal(const struct cpos *p, struct cmove *out) {
    struct cmove all[CH_MAXMOVES];
    struct cpos t = *p;
    struct cundo u;
    int n = chess_pseudo(p, all, 0), i, k = 0;
    for(i = 0; i < n; i++) if(chess_make(&t, &all[i], &u)) { chess_unmake(&t, &u); out[k++] = all[i]; }
    return k;
}

int chess_find(const struct cpos *p, int from, int to, int promo, struct cmove *m) {
    struct cmove l[CH_MAXMOVES];
    int n = chess_legal(p, l), i;
    for(i = 0; i < n; i++)
        if(l[i].from == from && l[i].to == to && (!(l[i].flags & CM_PROMO) || l[i].promo == (promo ? promo : CH_QUEEN))) {
            *m = l[i];
            return 1;
        }
    return 0;
}

void chess_san(const struct cpos *p, const struct cmove *m, char *out) {
    struct cmove l[CH_MAXMOVES];
    struct cpos t = *p;
    struct cundo u;
    int k = 0, pc = p->sq[m->from], kind = CH_KIND(pc), n, i, same_file = 0, same_rank = 0, others = 0;
    if(m->flags & CM_CASTLE) {
        const char *c = CH_FILE(m->to) == 6 ? "O-O" : "O-O-O";
        while(*c) out[k++] = *c++;
    } else {
        if(kind != CH_PAWN) {
            out[k++] = letters[kind];
            n = chess_legal(p, l);
            for(i = 0; i < n; i++) {                    /* another piece of the kind that goes there too */
                if(l[i].to != m->to || l[i].from == m->from || p->sq[l[i].from] != pc) continue;
                others++;
                if(CH_FILE(l[i].from) == CH_FILE(m->from)) same_file = 1;
                if(CH_RANK(l[i].from) == CH_RANK(m->from)) same_rank = 1;
            }
            if(others) {
                if(!same_file) out[k++] = (char)('a' + CH_FILE(m->from));
                else if(!same_rank) out[k++] = (char)('1' + CH_RANK(m->from));
                else { out[k++] = (char)('a' + CH_FILE(m->from)); out[k++] = (char)('1' + CH_RANK(m->from)); }
            }
        } else if(m->flags & CM_CAPTURE) out[k++] = (char)('a' + CH_FILE(m->from));
        if(m->flags & CM_CAPTURE) out[k++] = 'x';
        out[k++] = (char)('a' + CH_FILE(m->to));
        out[k++] = (char)('1' + CH_RANK(m->to));
        if(m->flags & CM_PROMO) { out[k++] = '='; out[k++] = letters[m->promo]; }
    }
    if(chess_make(&t, m, &u)) {
        if(chess_in_check(&t)) out[k++] = chess_legal(&t, l) ? '+' : '#';
    }
    out[k] = 0;
}

int chess_parse(const struct cpos *p, const char *s, struct cmove *m) {
    struct cmove l[CH_MAXMOVES];
    char w[8];
    int n = chess_legal(p, l), i;
    /* coordinates: e2e4, e7e8q */
    if(s[0] >= 'a' && s[0] <= 'h' && s[1] >= '1' && s[1] <= '8' && s[2] >= 'a' && s[2] <= 'h' && s[3] >= '1' &&
       s[3] <= '8')
        return chess_find(p, CH_SQ(s[0] - 'a', s[1] - '1'), CH_SQ(s[2] - 'a', s[3] - '1'), s[4] ? kind_of(s[4]) : 0, m);
    for(i = 0; i < n; i++) {
        int a = 0, b = 0;
        chess_san(p, &l[i], w);
        /* the written move matches with or without its check sign */
        while(w[a] && s[b] && w[a] == s[b]) { a++; b++; }
        if((!w[a] || w[a] == '+' || w[a] == '#') && (!s[b] || s[b] == '+' || s[b] == '#')) { *m = l[i]; return 1; }
    }
    return 0;
}

long chess_perft(struct cpos *p, int depth) {
    struct cmove l[CH_MAXMOVES];
    struct cundo u;
    long total = 0;
    int n, i;
    if(!depth) return 1;
    n = chess_pseudo(p, l, 0);
    for(i = 0; i < n; i++) {
        if(!chess_make(p, &l[i], &u)) continue;
        total += chess_perft(p, depth - 1);
        chess_unmake(p, &u);
    }
    return total;
}

/**** a game ****/

void cgame_new(struct cgame *g, const struct cpos *from) {
    chess_init();
    memset(g, 0, sizeof(*g));
    if(from) g->pos = *from;
    else chess_start(&g->pos);
    g->start = g->pos;
    g->hashes[0] = g->pos.hash;
    g->hashes2[0] = g->pos.hash2;
}

int cgame_play(struct cgame *g, const struct cmove *m) {
    struct cmove legal;
    if(g->n >= CH_HISTORY || !chess_find(&g->pos, m->from, m->to, m->promo, &legal)) return 0;
    chess_san(&g->pos, &legal, g->san[g->n]);
    chess_make(&g->pos, &legal, &g->undo[g->n]);
    g->n++;
    g->hashes[g->n] = g->pos.hash;
    g->hashes2[g->n] = g->pos.hash2;
    return 1;
}

int cgame_takeback(struct cgame *g) {
    if(!g->n) return 0;
    g->n--;
    chess_unmake(&g->pos, &g->undo[g->n]);
    return 1;
}

int cgame_repetitions(const struct cgame *g) {
    int i, count = 1;
    /* only positions since the last capture or pawn move can repeat, and only with the same side to move */
    for(i = g->n - 2; i >= 0 && i >= g->n - g->pos.halfmove; i -= 2)
        if(g->hashes[i] == g->pos.hash && g->hashes2[i] == g->pos.hash2) count++;
    return count;
}

/* neither side can mate by any series of moves: K v K, K and a knight or a bishop v K, and bishops all on one colour */
static int dead(const struct cpos *p) {
    int s, minors = 0, bishops_light = 0, bishops_dark = 0, knights = 0;
    for(s = 0; s < 128; s++) {
        int k;
        if(!CH_ON(s) || !p->sq[s]) continue;
        k = CH_KIND(p->sq[s]);
        if(k == CH_KING) continue;
        if(k == CH_PAWN || k == CH_ROOK || k == CH_QUEEN) return 0;
        minors++;
        if(k == CH_KNIGHT) knights++;
        else if((CH_FILE(s) + CH_RANK(s)) & 1) bishops_light++;
        else bishops_dark++;
    }
    if(minors <= 1) return 1;
    return !knights && (!bishops_light || !bishops_dark);
}

int cgame_status(const struct cgame *g) {
    struct cmove l[CH_MAXMOVES];
    if(!chess_legal(&g->pos, l)) return chess_in_check(&g->pos) ? CH_MATE : CH_STALEMATE;
    if(dead(&g->pos)) return CH_MATERIAL;
    if(g->pos.halfmove >= 100) return CH_FIFTY;
    if(cgame_repetitions(g) >= 3) return CH_THREEFOLD;
    return CH_GOING;
}
