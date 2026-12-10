/* Host tests for the Text Adventure's Z-machine and screen model (user/wstory/zmachine.c, screen.c; 12/10/26, the games
   pack): stories made by tools/zstory.py (its directory the argument): zops.z5 runs instructions and prints what they
   gave (arithmetic, shifts, the stack in place, comparisons, stream 3, tables, catch and throw, arguments, the
   predictable generator, properties, attributes, the object tree, tokenise and encode_text, print_table, Unicode,
   verify, the upper window's cursor, undo); "The Tide Pool" played in version 3 (the status line the machine draws,
   save and restore through Quetzal, the score) and in version 5 (the story's own status line, undo, a restore that
   says so); bad files refused; a story's damage stopping the story, never the program; the screen model's wrapping, its
   paragraphs' ring, the upper window's clipping. Built and run by `make unittest`. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zmachine.h"
#include "screen.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static struct screen scr;
static struct zm z;
static char text[65536];
static const char *dir = "build/host/stories";

static unsigned char *slurp(const char *name, unsigned *n) {
    char path[512];
    FILE *f;
    unsigned char *b;
    long len;
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "rb");
    if(!f) { printf("FAIL: cannot open %s\n", path); failed++; return NULL; }
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc((size_t)len);
    if(b && fread(b, 1, (size_t)len, f) != (size_t)len) { free(b); b = NULL; }
    fclose(f);
    *n = (unsigned)len;
    return b;
}

static const char *screen_text(void) {
    scr_text(&scr, text, sizeof(text));
    return text;
}

static int says(const char *s) {
    return strstr(screen_text(), s) != NULL;
}

static int run(void) {
    return zm_run(&z, 1000000);
}

/* a line typed, then the story runs until it waits again */
static int type(const char *line) {
    zm_line(&z, line, ZK_RETURN);
    return run();
}

static void test_zops(void) {
    unsigned n;
    unsigned char *f = slurp("zops.z5", &n);
    char row[64];
    if(!f) return;
    scr_init(&scr, 80, 25, 5);
    CHECK(zm_load(&z, f, n, &scr, 1) == 0 && z.version == 5);
    CHECK(run() == ZM_QUIT);
    if(z.state == ZM_ERROR) printf("zops: %s\n", zm_error(&z));
    CHECK(says("add=-5536\n") && says("sub=-4\n") && says("mul=-21\n"));
    CHECK(says("div=-3\n") && says("mod=-1\n") && says("div2=-3\n") && says("mod2=1\n"));
    CHECK(says("or=255\n") && says("and=15\n") && says("not=-1\n"));
    CHECK(says("lsh=8\n") && says("rsh=16384\n") && says("ash=-4\n"));
    CHECK(says("stk=77\n") && says("cmp=ok\n") && says("s3=5h\n"));
    CHECK(says("scan=") && says("copy=40\n") && says("throw=99\n") && !says("not reached") && says("args=2y3n\n"));
    CHECK(says("rnd=1231\n"));
    CHECK(says("prop=4660\n") && says("prop1=1\n") && says("pdef=0\n") && says("plen=6\n") && says("pnext=5\n"));
    CHECK(says("put=999\n") && says("attr=ok\n") && says("tree=pin ball cube 0\n"));
    CHECK(says("tok=27+\n") && says("enc=ok\n") && says("ab\ncd\n") && says("\xc3\xa9" "1\n") && says("verify=ok\n"));
    CHECK(says("cur=25\n") && says("undo=1\n") && says("done\n"));
    scr_upper_text(&scr, 1, row, sizeof(row));
    CHECK(!strcmp(row, "  UP"));
    zm_free(&z);
    scr_free(&scr);
    free(f);
}

static unsigned char saved[8192];
static unsigned saved_len;

static void test_tidepool3(void) {
    unsigned n, len;
    unsigned char *f = slurp("tidepool.z3", &n);
    char st[128];
    const unsigned char *d;
    if(!f) return;
    scr_init(&scr, 70, 24, 3);
    CHECK(zm_load(&z, f, n, &scr, 7) == 0 && z.version == 3 && zm_release(&z) == 1);
    {
        char serial[7];
        zm_serial(&z, serial);
        CHECK(!strcmp(serial, "261210"));
    }
    CHECK(run() == ZM_LINE && says("THE TIDE POOL") && says("Beach\nWet sand runs north"));
    scr_status_text(&scr, st, sizeof(st));
    CHECK(!strncmp(st, " Beach", 6) && strstr(st, "Score: 0  Moves: 0"));
    CHECK(z.mem[1] & 0x20);                                 /* split screen available */
    CHECK(type("north") == ZM_LINE && says("Tide Pool\nClear water") && says("There is a spiral shell here."));
    CHECK(type("TAKE Shell") == ZM_LINE && says("Taken. It is cool"));
    CHECK(type("take shell") == ZM_LINE && says("You already have it."));
    CHECK(type("i") == ZM_LINE && says("You carry: spiral shell."));
    CHECK(type("xyzzy") == ZM_LINE && says("That is not a word I know."));
    CHECK(type("") == ZM_LINE && says("I beg your pardon?"));
    scr_status_text(&scr, st, sizeof(st));
    CHECK(strstr(st, "Tide Pool") && strstr(st, "Score: 10  Moves: 4"));
    /* save: the machine asks for a file; the bytes are a Quetzal FORM */
    CHECK(type("save") == ZM_SAVE);
    d = zm_save_data(&z, &len);
    CHECK(d && len > 40 && len < sizeof(saved) && !memcmp(d, "FORM", 4) && !memcmp(d + 8, "IFZSIFhd", 8));
    if(d && len < sizeof(saved)) { memcpy(saved, d, len); saved_len = len; }
    zm_saved(&z, 1);
    CHECK(run() == ZM_LINE && says("Saved."));
    CHECK(type("south") == ZM_LINE && type("south") == ZM_LINE && says("Sea Cave"));
    /* restore: back at the pool with the shell, as when saved */
    CHECK(type("restore") == ZM_RESTORE);
    zm_restore(&z, saved, saved_len);
    CHECK(run() == ZM_LINE);
    scr_status_text(&scr, st, sizeof(st));
    CHECK(strstr(st, "Tide Pool") && strstr(st, "Moves: 5"));
    /* a restore of something else fails, and the story says so */
    CHECK(type("restore") == ZM_RESTORE);
    zm_restore(&z, (const unsigned char *)"FORM\0\0\0\4IFZS", 12);
    CHECK(run() == ZM_LINE && says("Failed."));
    CHECK(type("restore") == ZM_RESTORE);
    {
        unsigned char other[8192];
        memcpy(other, saved, saved_len);
        other[8 + 8 + 2] ^= 1;                              /* another serial */
        zm_restore(&z, other, saved_len);
    }
    CHECK(run() == ZM_LINE);
    /* a save the program could not write */
    CHECK(type("save") == ZM_SAVE);
    zm_saved(&z, 0);
    CHECK(run() == ZM_LINE && says("Failed."));
    /* the end */
    CHECK(type("s") == ZM_LINE && type("s") == ZM_LINE && type("drop shell") == ZM_QUIT && says("*** The end ***"));
    zm_free(&z);
    scr_free(&scr);
    free(f);
}

static void test_tidepool5(void) {
    unsigned n, len;
    unsigned char *f = slurp("tidepool.z5", &n);
    char row[128];
    const unsigned char *d;
    static unsigned char save5[8192];
    unsigned save5_len = 0;
    if(!f) return;
    scr_init(&scr, 60, 20, 5);
    CHECK(zm_load(&z, f, n, &scr, 9) == 0 && z.version == 5);
    CHECK(z.mem[0x21] == 60 && z.mem[0x20] == 20);          /* the screen's size in the header */
    CHECK(run() == ZM_LINE && says("Beach\nWet sand"));
    CHECK(scr.split == 1);
    scr_upper_text(&scr, 0, row, sizeof(row));
    CHECK(!strncmp(row, " Beach", 6) && strstr(row, "Score: 0") && scr.upper[0][1].style == ZS_REVERSE);
    CHECK(type("n") == ZM_LINE && type("take shell") == ZM_LINE);
    scr_upper_text(&scr, 0, row, sizeof(row));
    CHECK(strstr(row, "Tide Pool") && strstr(row, "Score: 10"));
    /* undo: the take undone, the shell back in the pool */
    CHECK(type("undo") == ZM_LINE && says("[The last turn is undone.]"));
    scr_upper_text(&scr, 0, row, sizeof(row));
    CHECK(strstr(row, "Score: 0"));
    CHECK(type("i") == ZM_LINE && says("You are empty-handed."));
    CHECK(type("take shell") == ZM_LINE && type("save") == ZM_SAVE);
    d = zm_save_data(&z, &len);
    if(d && len < sizeof(save5)) { memcpy(save5, d, len); save5_len = len; }
    zm_saved(&z, 1);
    CHECK(run() == ZM_LINE && says("Saved."));
    CHECK(type("drop shell") == ZM_LINE && type("restore") == ZM_RESTORE);
    zm_restore(&z, save5, save5_len);
    CHECK(run() == ZM_LINE && says("Restored.\nTide Pool"));
    CHECK(type("i") == ZM_LINE && says("You carry: spiral shell."));
    CHECK(type("restore") == ZM_RESTORE);
    zm_restore(&z, NULL, 0);                                /* none chosen */
    CHECK(run() == ZM_LINE && says("Failed."));
    CHECK(type("quit") == ZM_QUIT && says("Goodbye."));
    /* restart: as it began */
    zm_restart(&z);
    CHECK(run() == ZM_LINE && says("THE TIDE POOL") && z.mem[0x21] == 60);
    zm_free(&z);
    scr_free(&scr);
    free(f);
}

static void test_bad(void) {
    unsigned char b[256];
    unsigned n, i;
    unsigned char *f;
    scr_init(&scr, 80, 25, 3);
    memset(b, 0, sizeof(b));
    CHECK(zm_load(&z, b, 10, &scr, 1) < 0 && strstr(zm_error(&z), "too short"));
    b[0] = 6;
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) < 0 && strstr(zm_error(&z), "version 6"));
    b[0] = 9;
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) < 0);
    b[0] = 3;
    b[0x0E] = 0xFF;                                         /* the dynamic memory past the file */
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) < 0 && strstr(zm_error(&z), "dynamic"));
    /* a story whose code runs off its end stops with an error */
    b[0x0E] = 0; b[0x0F] = 0x40;
    b[0x06] = 0; b[0x07] = 0x7E;
    b[0x7E] = 0xB2;                                         /* print, and its text runs past the end */
    b[0x7F] = 0x11;
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) == 0 && run() == ZM_ERROR && strstr(zm_error(&z), "past"));
    zm_free(&z);
    /* a write to static memory, a division by zero, a return from main */
    b[0x7E] = 0xE1; b[0x7F] = 0x57; b[0x80] = 0x50; b[0x81] = 0x00; b[0x82] = 0x01;   /* storew 0x5000 0 1 */
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) == 0 && run() == ZM_ERROR);
    zm_free(&z);
    b[0x7E] = 0x17; b[0x7F] = 5; b[0x80] = 0; b[0x81] = 0;  /* div 5 0 -> sp */
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) == 0 && run() == ZM_ERROR && strstr(zm_error(&z), "division"));
    zm_free(&z);
    b[0x7E] = 0xB0;                                         /* rtrue in the main routine */
    CHECK(zm_load(&z, b, sizeof(b), &scr, 1) == 0 && run() == ZM_ERROR && strstr(zm_error(&z), "main"));
    zm_free(&z);
    /* every byte of a real story changed in turn: it runs or stops, never more */
    f = slurp("tidepool.z3", &n);
    if(f) {
        for(i = 0; i < n; i++) {
            unsigned char keep = f[i];
            f[i] ^= 0xA5;
            if(zm_load(&z, f, n, &scr, 1) == 0) {
                int s = zm_run(&z, 20000);
                if(s == ZM_LINE) { zm_line(&z, "north", ZK_RETURN); zm_run(&z, 20000); }
                zm_free(&z);
            }
            scr_free(&scr);
            scr_init(&scr, 80, 25, 3);
            f[i] = keep;
        }
        CHECK(1);
        free(f);
    }
    scr_free(&scr);
}

static void test_screen(void) {
    struct zrow rows[16];
    char t[256];
    int n, i;
    const struct zcell *c;
    scr_init(&scr, 20, 10, 5);
    scr_puts(&scr, "the quick brown fox jumps over the lazy dog\nsecond");
    n = scr_wrap(&scr, 20, rows, 16);
    CHECK(n == 4);
    c = scr_row_cells(&scr, &rows[0]);
    CHECK(rows[0].len == 19 && c[0].cp == 't' && c[18].cp == 'x');   /* broken at a space, the space dropped */
    CHECK(rows[1].len == 19);
    CHECK(rows[3].len == 6);
    /* the input after the last paragraph */
    scr.reading = 1;
    scr.input[0] = 'g'; scr.input[1] = 'o';
    scr.ilen = 2;
    n = scr_wrap(&scr, 20, rows, 16);
    CHECK(rows[n - 1].para == -1 && rows[n - 1].len == 8 && scr_row_cells(&scr, &rows[n - 1])[6].cp == 'g');
    scr.reading = 0;
    scr.ilen = 0;
    /* the last rows only */
    n = scr_wrap(&scr, 20, rows, 2);
    CHECK(n == 2 && rows[1].len == 6);
    /* the upper window: clipped, its cursor from 1 */
    scr_split(&scr, 2);
    scr_set_window(&scr, 1);
    scr_cursor(&scr, 2, 18);
    scr_puts(&scr, "abcdef");
    scr_upper_text(&scr, 1, t, sizeof(t));
    CHECK(!strcmp(t, "                 abc"));
    scr_cursor(&scr, 5, 1);
    scr_puts(&scr, "lost");
    scr_upper_text(&scr, 4, t, sizeof(t));
    CHECK(!t[0]);
    scr_set_window(&scr, 0);
    scr_erase(&scr, -1);
    CHECK(scr.split == 0 && scr.count == 0);
    /* the ring keeps the newest ZS_PARAS */
    for(i = 0; i < ZS_PARAS + 50; i++) { char b[16]; snprintf(b, sizeof(b), "p%d\n", i); scr_puts(&scr, b); }
    CHECK(scr.count == ZS_PARAS);
    scr_text(&scr, text, sizeof(text));
    CHECK(strstr(text, "p449") && !strstr(text, "p49\n"));
    /* a paragraph longer than the screen: its end shown */
    scr_erase(&scr, 0);
    for(i = 0; i < 3000; i++) scr_put(&scr, 'a' + i % 7 == 'a' ? ' ' : 'a' + i % 7);
    n = scr_wrap(&scr, 20, rows, 10);
    CHECK(n == 10 && rows[9].para >= 0);
    /* the status line: left and right */
    scr_status(&scr, "Here", "Score: 5");
    scr_status_text(&scr, t, sizeof(t));
    CHECK(!strncmp(t, " Here", 5) && strstr(t, "Score: 5") && (int)strlen(t) == 19);
    scr_free(&scr);
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    if(argc > 1) dir = argv[1];
    test_screen();
    test_zops();
    test_tidepool3();
    test_tidepool5();
    test_bad();
    printf("test_wstory: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
