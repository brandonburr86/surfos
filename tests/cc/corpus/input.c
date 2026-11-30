/* input: what a program is given when it starts and while it runs: main's arguments, the environment (as
   main's third argument, as environ and through getenv), and standard input read to its end in each of
   stdio's ways. The harness gives this test input.args, input.stdin and, as every test, CCTEST=corpus. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

int main(int argc, char **argv, char **envp) {
    char line[40], word[16];
    const char *value;
    long sum = 0;
    int i, c, n, lines = 0, letters = 0, cut = 0, found = 0;

    /* the arguments: argv[0] is the program's own name, which is not the test's to show */
    printf("%d arguments, then a null pointer: %d\n", argc - 1, argv[argc] == NULL);
    for(i = 1; i < argc; i++) printf("  %d: [%s] %d\n", i, argv[i], (int)strlen(argv[i]));
    printf("argv[0] is a name: %d\n", argv[0] != NULL && argv[0][0] != 0);
    if(argc > 2) printf("as numbers: %d %ld\n", atoi(argv[2]), strtol(argv[3], NULL, 16));

    /* the environment, three ways */
    value = getenv("CCTEST");
    printf("getenv: %s %d\n", value ? value : "(not set)", getenv("CCTEST_NOT_SET") == NULL);
    for(i = 0; envp[i]; i++) if(!strcmp(envp[i], "CCTEST=corpus")) found++;
    for(i = 0; environ[i]; i++) if(!strncmp(environ[i], "CCTEST=", 7)) found += 10;
    printf("envp and environ: %d %d\n", found, envp == environ);
    setenv("CCTEST", "changed", 1);
    printf("after setenv: %s\n", getenv("CCTEST"));

    /* standard input: a line, the next one a character at a time, numbers through sscanf, then all the rest */
    if(!fgets(line, sizeof(line), stdin)) { printf("no input\n"); return 1; }
    printf("fgets: %s", line);
    printf("getchar:");
    while((c = getchar()) != EOF && c != '\n') printf(" %c", toupper(c));
    printf("\n");
    c = getc(stdin);
    ungetc(c, stdin);
    printf("pushed back: %c\n", c);
    while(fgets(line, sizeof(line), stdin)) {
        if(!strchr(line, '\n')) cut++;                          /* a line longer than the buffer comes in pieces */
        else lines++;
        if(sscanf(line, "%15s %d", word, &n) == 2 && !strcmp(word, "add")) sum += n;
        for(i = 0; line[i]; i++) letters += isalpha((unsigned char)line[i]) != 0;
    }
    printf("the rest: %d lines, %d cut, %d letters, sum %ld\n", lines, cut, letters, sum);
    printf("at the end: %d %d %d\n", feof(stdin) != 0, ferror(stdin), getchar() == EOF);
    n = (int)read(0, line, sizeof(line));
    printf("read() after the end: %d\n", n);
    return argc;
}
