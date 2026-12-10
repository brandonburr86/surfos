/* Host tests for Chess's rules and the computer's play (user/wchess/chess.c and engine.c; 12/10/26, the games pack):
   perft counts of the initial position and of the positions every move generator is checked against (published
   counts, facts of chess, as the Chess Programming Wiki lists them), which cover castling through and out of check,
   en passant (with a pinned pawn), promotions and their captures; FEN read and written again; algebraic notation:
   disambiguation by file, rank and both, captures, castling, promotion, check and mate, and moves read back; a game:
   moves played and taken back, fool's mate, stalemate, the fifty-move rule, a third repetition, dead positions; the
   keys kept by make() equal to keys made fresh; and the engine: mate in one, mate in two, winning a hanging queen,
   not taking a defended pawn with the queen, its clock and node limits, and a fake clock. Built and run by `make
   unittest`. */
#include <stdio.h>
#include <string.h>
#include "chess.h"
#include "engine.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static long perft_of(const char *fen, int depth) {
    struct cpos p;
    if(!chess_fen(&p, fen)) return -1;
    return chess_perft(&p, depth);
}

static void test_perft(void) {
    const char *start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const char *kiwi = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
    const char *pos3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
    const char *pos4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
    const char *pos5 = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8";
    CHECK(perft_of(start, 1) == 20);
    CHECK(perft_of(start, 2) == 400);
    CHECK(perft_of(start, 3) == 8902);
    CHECK(perft_of(start, 4) == 197281);
    CHECK(perft_of(kiwi, 1) == 48);
    CHECK(perft_of(kiwi, 2) == 2039);
    CHECK(perft_of(kiwi, 3) == 97862);
    CHECK(perft_of(pos3, 1) == 14);
    CHECK(perft_of(pos3, 2) == 191);
    CHECK(perft_of(pos3, 3) == 2812);
    CHECK(perft_of(pos3, 4) == 43238);
    CHECK(perft_of(pos4, 1) == 6);
    CHECK(perft_of(pos4, 2) == 264);
    CHECK(perft_of(pos4, 3) == 9467);
    CHECK(perft_of(pos5, 1) == 44);
    CHECK(perft_of(pos5, 2) == 1486);
    CHECK(perft_of(pos5, 3) == 62379);
}

static void test_fen(void) {
    struct cpos p;
    char b[100];
    const char *kiwi = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
    CHECK(chess_fen(&p, kiwi));
    chess_to_fen(&p, b, sizeof(b));
    CHECK(!strcmp(b, kiwi));
    chess_start(&p);
    chess_to_fen(&p, b, sizeof(b));
    CHECK(!strcmp(b, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    CHECK(!chess_fen(&p, "8/8/8/8/8/8/8/8 w - - 0 1"));              /* no kings */
    CHECK(!chess_fen(&p, "4k3/8/8/8/8/8/8/4K2P w - - 0 1"));         /* a pawn on the first rank */
    CHECK(chess_fen(&p, "4k3/8/8/8/8/8/8/4K2R b - - 0 1"));         /* fine */
    CHECK(!chess_fen(&p, "4k2R/8/8/8/8/8/8/4K3 w - - 0 1"));         /* the side not to move in check */
    CHECK(!chess_fen(&p, "rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    CHECK(chess_fen(&p, "4k3/8/8/8/8/8/8/R3K3 w KQkq - 0 1") && p.castle == CH_WQ);   /* rights it cannot have go */
}

static void san_of(const char *fen, const char *move, const char *want) {
    struct cpos p;
    struct cmove m;
    char b[8];
    int ok = chess_fen(&p, fen) && chess_parse(&p, move, &m);
    if(ok) chess_san(&p, &m, b);
    CHECK(ok && !strcmp(b, want));
    if(!ok || strcmp(b, want)) printf("  %s: %s gives %s, not %s\n", fen, move, ok ? b : "(none)", want);
}

static void test_san(void) {
    const char *start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    san_of(start, "e2e4", "e4");
    san_of(start, "g1f3", "Nf3");
    san_of(start, "Nc3", "Nc3");
    san_of("4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1", "e1g1", "O-O");
    san_of("4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1", "e1c1", "O-O-O");
    san_of("4k3/8/8/8/8/8/8/R4RK1 w - - 0 1", "a1d1", "Rad1");                   /* by file */
    san_of("4k3/R7/8/8/8/8/8/R3K3 w - - 0 1", "a1a4", "R1a4");                     /* by rank */
    san_of("7k/8/8/8/2Q1Q3/8/2Q5/4K3 w - - 0 1", "c4d3", "Qc4d3");                /* by both */
    san_of("4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1", "e4d5", "exd5");
    san_of("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1", "e5d6", "exd6");                  /* en passant */
    san_of("8/4P3/8/8/8/8/k7/4K3 w - - 0 1", "e7e8q", "e8=Q");
    san_of("2k5/4P3/8/8/8/8/8/4K3 w - - 0 1", "e7e8n", "e8=N");
    san_of("2k5/4P3/8/8/8/8/8/4K3 w - - 0 1", "e7e8q", "e8=Q+");
    san_of("6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1", "Ra8", "Ra8#");
    san_of("6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1", "Ra8#", "Ra8#");
}

static void play(struct cgame *g, const char *moves) {
    char w[16];
    while(*moves) {
        int k = 0;
        struct cmove m;
        while(*moves == ' ') moves++;
        while(*moves && *moves != ' ' && k < 15) w[k++] = *moves++;
        w[k] = 0;
        if(!k) break;
        if(!chess_parse(&g->pos, w, &m) || !cgame_play(g, &m)) { printf("  cannot play %s\n", w); failed++; return; }
    }
}

static void test_game(void) {
    struct cgame g;
    struct cpos p;
    struct cmove l[CH_MAXMOVES];
    int n, i;
    cgame_new(&g, NULL);
    CHECK(cgame_status(&g) == CH_GOING && chess_legal(&g.pos, l) == 20);
    play(&g, "f3 e5 g4 Qh4");
    CHECK(cgame_status(&g) == CH_MATE && !strcmp(g.san[3], "Qh4#"));
    CHECK(cgame_takeback(&g) && cgame_status(&g) == CH_GOING && g.n == 3 && g.pos.side == CH_BLACK);
    while(cgame_takeback(&g)) {}
    chess_start(&p);
    CHECK(!memcmp(&g.pos, &p, sizeof(p)));
    /* stalemate */
    CHECK(chess_fen(&p, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"));
    cgame_new(&g, &p);
    CHECK(cgame_status(&g) == CH_STALEMATE);
    /* the fifty-move rule */
    CHECK(chess_fen(&p, "4k3/8/8/8/8/8/8/R3K3 w - - 99 80"));
    cgame_new(&g, &p);
    CHECK(cgame_status(&g) == CH_GOING);
    play(&g, "Ra2");
    CHECK(cgame_status(&g) == CH_FIFTY);
    /* a third repetition */
    cgame_new(&g, NULL);
    play(&g, "Nf3 Nf6 Ng1 Ng8 Nf3 Nf6 Ng1");
    CHECK(cgame_status(&g) == CH_GOING && cgame_repetitions(&g) == 2);
    play(&g, "Ng8");
    CHECK(cgame_status(&g) == CH_THREEFOLD);
    /* dead positions */
    CHECK(chess_fen(&p, "4k3/8/8/8/8/8/8/4KN2 w - - 0 1"));
    cgame_new(&g, &p);
    CHECK(cgame_status(&g) == CH_MATERIAL);
    CHECK(chess_fen(&p, "4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1"));     /* bishops on one colour */
    cgame_new(&g, &p);
    CHECK(cgame_status(&g) == CH_MATERIAL);
    CHECK(chess_fen(&p, "4k1b1/8/8/8/8/8/8/2B1K3 w - - 0 1"));    /* on both */
    cgame_new(&g, &p);
    CHECK(cgame_status(&g) == CH_GOING);
    /* the keys make() keeps are the keys made fresh, along a game with every kind of move */
    cgame_new(&g, NULL);
    play(&g, "e4 d5 exd5 c5 dxc6 Nf6 cxb7 Bd7 bxa8=Q Nc6 Nf3 e5 Bb5 Be7 O-O O-O");
    {
        char fen[100];
        struct cpos q;
        chess_to_fen(&g.pos, fen, sizeof(fen));
        CHECK(chess_fen(&q, fen) && q.hash == g.pos.hash && q.hash2 == g.pos.hash2);
        CHECK(!strcmp(g.san[4], "dxc6") && !strcmp(g.san[8], "bxa8=Q") && !strcmp(g.san[14], "O-O"));
    }
    /* no move a legal list leaves the king in check */
    n = chess_legal(&g.pos, l);
    for(i = 0; i < n; i++) {
        struct cpos t = g.pos;
        struct cundo u;
        CHECK(chess_make(&t, &l[i], &u));
    }
}

static unsigned fake_ms;
static unsigned fake_now(void) { return fake_ms += 1; }   /* a millisecond a call */

static int best_is(const char *fen, int depth, const char *want) {
    struct cgame g;
    struct cpos p;
    struct en_limits lim;
    struct en_result r;
    char b[8];
    memset(&lim, 0, sizeof(lim));
    lim.depth = depth;
    if(!chess_fen(&p, fen)) return 0;
    cgame_new(&g, &p);
    if(!engine_think(&g, &lim, &r)) return 0;
    chess_san(&g.pos, &r.move, b);
    if(strcmp(b, want)) printf("  %s: plays %s (score %d), not %s\n", fen, b, r.score, want);
    return !strcmp(b, want);
}

static void test_engine(void) {
    struct cgame g;
    struct cpos p;
    struct en_limits lim;
    struct en_result r;
    CHECK(best_is("6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1", 2, "Ra8#"));                 /* mate in one */
    CHECK(best_is("4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1", 3, "Rxd5"));               /* a hanging queen */
    CHECK(!best_is("4k3/3p4/8/8/8/8/3Q4/4K3 w - - 0 1", 3, "Qxd7+"));            /* a pawn the king defends */
    /* mate is scored as mate */
    memset(&lim, 0, sizeof(lim));
    lim.depth = 3;
    chess_fen(&p, "6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1");
    cgame_new(&g, &p);
    CHECK(engine_think(&g, &lim, &r) && r.score == EN_MATE - 1);
    /* mate in two (the ladder: Ra7 or Rb7 first, then the other rook to the eighth) */
    lim.depth = 4;
    chess_fen(&p, "7k/8/8/8/8/8/R7/1R4K1 w - - 0 1");
    cgame_new(&g, &p);
    CHECK(engine_think(&g, &lim, &r) && r.score == EN_MATE - 3 && CH_RANK(r.move.to) == 6);
    /* no move: none */
    chess_fen(&p, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    cgame_new(&g, &p);
    CHECK(!engine_think(&g, &lim, &r));
    /* the clock: a fake one, a millisecond a look; it stops early and still gives a legal move */
    memset(&lim, 0, sizeof(lim));
    lim.depth = 30;
    lim.ms = 200;
    lim.now = fake_now;
    cgame_new(&g, NULL);
    CHECK(engine_think(&g, &lim, &r) && r.depth >= 1 && r.depth < 30);
    {
        struct cmove m;
        CHECK(chess_find(&g.pos, r.move.from, r.move.to, r.move.promo, &m));
    }
    /* the node limit */
    memset(&lim, 0, sizeof(lim));
    lim.depth = 30;
    lim.max_nodes = 5000;
    CHECK(engine_think(&g, &lim, &r) && r.nodes < 5000 + 2048);
    /* the noise: Easy's mistakes vary its choices from seed to seed in a quiet position */
    {
        int seed, differ = 0;
        struct en_result first;
        memset(&lim, 0, sizeof(lim));
        lim.depth = 2;
        lim.noise = 80;
        for(seed = 1; seed <= 8; seed++) {
            lim.seed = (unsigned)seed * 7777;
            engine_think(&g, &lim, &r);
            if(seed == 1) first = r;
            else if(r.move.from != first.move.from || r.move.to != first.move.to) differ = 1;
        }
        CHECK(differ);
    }
    /* the score is symmetric: the start is level */
    chess_start(&p);
    CHECK(engine_eval(&p) == 0);
}

int main(void) {
    chess_init();
    test_perft();
    test_fen();
    test_san();
    test_game();
    test_engine();
    printf("test_wchess: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
