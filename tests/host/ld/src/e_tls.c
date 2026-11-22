/* tests/host/ld fixture: thread-local storage, which SurfOS programs do not have */
__thread int per_thread = 4;

int reads_tls(void) {
    return per_thread;
}
