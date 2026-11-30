/*
SurfOS C toolchain: the symbols of an object, a program or an archive, as text
----------------------
File: nm.h      Date: 11/22/26
----------------------
nm_list() writes what the program nm prints, in GNU nm's form: the value in eight hexadecimal
digits (eight spaces for a symbol that has none), a letter, the name.

    T t  code                 D d  data                B b  zeroed data (.bss)
    R r  read-only data       A a  an absolute value   C    a common symbol
    U    undefined            W w  weak (w: and undefined)      V v  a weak object
    N n  in a section that is not loaded (N for a local symbol too when it is debug information)
    i    an indirect function                  ?    in a section that is not loaded and may be written

A capital is a symbol other files see, a small letter a local one. Symbols that only name a
section or a source file are left out. A common symbol is listed with its size, as GNU's nm
lists it. The order is by name, or with numeric by value and then name (the undefined ones
first); symbols that still tie keep the order of the file, so the same file gives the same text
on every host. A control character in a name, and a byte that is no UTF-8, is written as \xNN
(ldelf.h).
*/

#ifndef _LD_NM_H
#define _LD_NM_H

#include "ldelf.h"

struct nm_opts {
    int externs_only;                           /* -g */
    int undefined_only;                         /* -u */
    int numeric;                                /* -n */
};

/* The listing of one file onto out. An archive lists each object in it under "\nmember:\n"; with label, any
   other file is listed under "\nname:\n" (nm does that when it was given several). 0; 1 when the file is not
   one of the three kinds or is damaged (said through d); 2 when memory ran out. A file without symbols is
   said as a note, and is no error. */
int nm_list(const struct nm_opts *o, const char *name, const void *data, size_t len, int label, struct tc_buf *out,
            struct tc_diag *d);

#endif
