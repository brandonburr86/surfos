/* tests/host/ld fixture: a call to a function no object has */
extern int missing_function(int);
extern int missing_data;

int needs_missing(int x) {
    return missing_function(x) + missing_data;
}
