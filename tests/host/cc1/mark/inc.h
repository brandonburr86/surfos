/* cc1 oracle: a header with a mistake on its line 4, for the markers a preprocessor writes */
struct pair { int a, b; };
static int twice(int x) {
    return x * undeclared_in_header;
}
