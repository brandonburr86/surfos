/* tests/host/ld fixture, and rootfs/share/ld/main.obj: the program the smoke test links on SurfOS. say() and
   answer are in the library libsay.a; never_called() is what --gc-sections leaves out. */
extern void say(const char *text);
extern int answer;

static const char words[] = "linked on SurfOS\n";

int never_called(void) {
    return answer + 1;
}

int main(void) {
    say(words);
    return answer;
}
