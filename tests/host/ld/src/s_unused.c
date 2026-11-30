/* tests/host/ld fixture, and the member unused.o of rootfs/share/ld/libsay.a: a member no program asks for */
int unused_value = 7;

int unused(void) {
    return unused_value;
}
