#!/bin/sh
# The execution oracle of cc1 (make unittest, where the host runs i386 programs: the devenv's Docker image).
#
#   oracle.sh CC1 WORKDIR [test.c ...]
#
# 1. Each program under tests/host/cc1/run is preprocessed by GCC (gcc -E -P, until the toolchain's own cpp
#    lands), compiled by cc1, assembled and linked by GCC, and run; its output and exit status must be those
#    of the same source built wholly by gcc -m32 -std=c99. With test.c arguments, only those, and no more.
# 2. The mixing test: tests/host/cc1/mix/callee.c and caller.c in all four pairings of the two compilers,
#    each of which must print what GCC's alone prints.
# 3. cc1 compiled by itself, and the two compilers' output compared for every source in the tree.
# 4. libsurf's, bc's and awk's own host tests, linked with objects cc1 made of their sources.
# 5. Programs gen.py writes by seed (initialisers, bit-field layouts, comparisons of integers with floating
#    values, prototypes with old-style definitions, declarations inside blocks, a very large function),
#    against GCC's.
# 6. The sources again through gcc -E with its line markers: the same assembly, and messages with the file
#    and line the markers give.
#
# GCC is run as -std=c99, whose floating evaluation (-fexcess-precision=standard, FLT_EVAL_METHOD 2 on the x87)
# is the one cc1 has: the default of -std=gnu99 is a variant with no definition.
#
# The tree's path must be one a shell does not split (the Docker volume's is /surfos).
set -u
CC1=$1
WORK=$2
shift 2
case "$CC1" in /*) ;; *) CC1=$(pwd)/$CC1 ;; esac
case "$WORK" in /*) ;; *) WORK=$(pwd)/$WORK ;; esac
ntests=$#
for t in "$@"; do case "$t" in /*) ;; *) t=$(pwd)/$t ;; esac; set -- "$@" "$t"; shift; done
cd "$(dirname "$0")/../../.." || exit 2         # the top of the tree: every path of it below is relative
HERE=tests/host/cc1
ROOT=.
GCC="${HOSTCC:-gcc} -m32"
CFLAGS="-std=c99 -fexcess-precision=standard -O0 -w -fno-pie -fno-builtin -fno-stack-protector"
LDFLAGS="-no-pie"
mkdir -p "$WORK"
pass=0
fail=0

# compile_cc1 src out.s: 0 when cc1 took it
compile_cc1() {
    $GCC -E -P -std=c99 "$1" -o "$2.i" || return 1
    "$CC1" -o "$2" "$2.i"
}

if [ $ntests -eq 0 ]; then set -- "$HERE"/run/*.c; fi
for t in "$@"; do
    n=$(basename "$t" .c)
    if ! $GCC $CFLAGS "$t" -o "$WORK/$n.gcc" $LDFLAGS -lm 2> "$WORK/$n.gcc.err"; then
        echo "FAIL $n: gcc does not take the test"; cat "$WORK/$n.gcc.err"; fail=$((fail + 1)); continue
    fi
    if ! compile_cc1 "$t" "$WORK/$n.s" 2> "$WORK/$n.cc1.err"; then
        echo "FAIL $n: cc1 does not take the test"; head -5 "$WORK/$n.cc1.err"; fail=$((fail + 1)); continue
    fi
    if ! $GCC -x assembler "$WORK/$n.s" -x none -o "$WORK/$n.cc1" $LDFLAGS -lm 2> "$WORK/$n.as.err"; then
        echo "FAIL $n: what cc1 wrote does not assemble or link"; head -5 "$WORK/$n.as.err"; fail=$((fail + 1)); continue
    fi
    # cc1 ends every file with .note.GNU-stack, as GCC does: GNU ld has nothing to say of an executable stack
    if grep -q "GNU-stack" "$WORK/$n.as.err"; then
        echo "FAIL $n: GNU ld warns of cc1's object:"; grep -m 2 "GNU-stack" "$WORK/$n.as.err"; fail=$((fail + 1)); continue
    fi
    "$WORK/$n.gcc" > "$WORK/$n.gcc.out" 2>&1; want=$?
    "$WORK/$n.cc1" > "$WORK/$n.cc1.out" 2>&1; got=$?
    if [ $want -ne $got ] || ! cmp -s "$WORK/$n.gcc.out" "$WORK/$n.cc1.out"; then
        echo "FAIL $n: status $got (gcc: $want), output differs:"
        diff "$WORK/$n.gcc.out" "$WORK/$n.cc1.out" | head -10
        fail=$((fail + 1))
    else
        pass=$((pass + 1))
    fi
done

if [ $ntests -eq 0 ]; then
    # the mixing test: G = gcc, C = cc1; callee then caller
    for f in callee caller; do
        # -fcommon: "int common_int;" is in both files, as cc1 writes a tentative definition (.comm)
        $GCC $CFLAGS -fcommon -c "$HERE/mix/$f.c" -o "$WORK/mix_$f.G.o" || fail=$((fail + 1))
        if compile_cc1 "$HERE/mix/$f.c" "$WORK/mix_$f.s" 2> "$WORK/mix_$f.err"; then
            $GCC -c -x assembler "$WORK/mix_$f.s" -o "$WORK/mix_$f.C.o" || fail=$((fail + 1))
        else
            echo "FAIL mix: cc1 does not take $f.c"; head -5 "$WORK/mix_$f.err"; fail=$((fail + 1))
        fi
    done
    for pair in GG GC CG CC; do
        a=$(echo $pair | cut -c1); b=$(echo $pair | cut -c2)
        if $GCC "$WORK/mix_callee.$a.o" "$WORK/mix_caller.$b.o" -o "$WORK/mix.$pair" $LDFLAGS -lm 2> "$WORK/mix.$pair.err"; then
            "$WORK/mix.$pair" > "$WORK/mix.$pair.out" 2>&1; st=$?
            if [ $pair = GG ]; then
                if [ $st -ne 0 ]; then echo "FAIL mix GG: status $st"; fail=$((fail + 1)); else pass=$((pass + 1)); fi
            elif [ $st -ne 0 ] || ! cmp -s "$WORK/mix.GG.out" "$WORK/mix.$pair.out"; then
                echo "FAIL mix $pair (callee by $a, caller by $b): status $st"
                diff "$WORK/mix.GG.out" "$WORK/mix.$pair.out" | head -10
                fail=$((fail + 1))
            else
                pass=$((pass + 1))
            fi
        else
            echo "FAIL mix $pair: does not link"; head -5 "$WORK/mix.$pair.err"; fail=$((fail + 1))
        fi
    done
fi
if [ $ntests -eq 0 ]; then
    # It compiles itself: cc1 (built by GCC) compiles its own sources into a second cc1, linked with GCC's
    # objects of the files that are not cc1's (main.c, tcbuf.c, tcfile.c: the mixing again). The second must
    # write, for every C source under user/ and for the tests, the very bytes the first wrote, and GNU as
    # must take them. (A source whose headers are not in the tree, Mbed TLS's before it is fetched, is left
    # out; one that cc1 refuses, for its inline assembly, must be refused by both.)
    CPP="$GCC -E -P -nostdinc -U__GNUC__ -I$ROOT/user/include -I$ROOT/user/cc -I$ROOT/user/bin -I$ROOT/user/undertow"
    CPP="$CPP -I$ROOT/third_party/mbedtls/include -idirafter $ROOT/include"
    set --
    ok=1
    for f in "$ROOT"/user/cc/cc1/*.c; do
        n=$(basename "$f" .c)
        [ "$n" = main ] && continue
        if $CPP "$f" -o "$WORK/self_$n.i" && "$CC1" -o "$WORK/self_$n.s" "$WORK/self_$n.i" 2> "$WORK/self_$n.err" \
           && $GCC -c -x assembler "$WORK/self_$n.s" -o "$WORK/self_$n.o"; then
            set -- "$@" "$WORK/self_$n.o"
        else
            echo "FAIL self: cc1 does not compile its own $n.c"; head -5 "$WORK/self_$n.err"; ok=0
        fi
    done
    if [ $ok -eq 1 ] && $GCC $CFLAGS -I"$ROOT/user/cc" "$@" "$ROOT/user/cc/cc1/main.c" "$ROOT/user/cc/tcbuf.c" \
        "$ROOT/user/cc/tcfile.c" -o "$WORK/cc1.second" $LDFLAGS 2> "$WORK/self_link.err"; then
        pass=$((pass + 1))
        same=0
        differ=0
        refused=0
        for f in $(find user -name '*.c' | sort) "$HERE"/run/*.c "$HERE"/mix/*.c; do
            n=$(echo "$f" | tr / _)
            $CPP -I"$(dirname "$f")" -DMBEDTLS_CONFIG_FILE='"tls_config.h"' "$f" -o "$WORK/c_$n.i" 2> /dev/null || continue
            "$CC1" -o "$WORK/c_$n.1.s" "$WORK/c_$n.i" 2> /dev/null; st1=$?
            "$WORK/cc1.second" -o "$WORK/c_$n.2.s" "$WORK/c_$n.i" 2> /dev/null; st2=$?
            [ $st1 -ne 0 ] && refused=$((refused + 1))
            if [ $st1 -ne $st2 ] || { [ $st1 -eq 0 ] && ! cmp -s "$WORK/c_$n.1.s" "$WORK/c_$n.2.s"; }; then
                echo "FAIL self: the second cc1 writes something else for $f"; differ=$((differ + 1))
            else
                same=$((same + 1))
                # and what it wrote is assembly that GNU as takes
                if [ $st1 -eq 0 ] && ! $GCC -c -x assembler "$WORK/c_$n.1.s" -o "$WORK/c_$n.o" 2> "$WORK/c_$n.as.err"; then
                    echo "FAIL corpus: GNU as does not take what cc1 wrote for $f"; head -3 "$WORK/c_$n.as.err"; differ=$((differ + 1))
                fi
            fi
        done
        echo "cc1 self: the second cc1 did as the first for $same sources ($refused of them refused by both)"
        if [ $differ -eq 0 ]; then pass=$((pass + 1)); else fail=$((fail + 1)); fi
    else
        echo "FAIL self: the second cc1 does not link"; head -5 "$WORK/self_link.err"; fail=$((fail + 1))
    fi
fi
if [ $ntests -eq 0 ]; then
    # Real code with tests of its own: libsurf's portable files (deflate and inflate among them), bc's logic
    # and all of awk, compiled by cc1 the way the Makefile compiles them with GCC for the host tests
    # (HOSTUSER_OBJ, the text track's, test_deflate's, bc's, awk's), then those tests as they are, built by
    # GCC and linked with cc1's objects. printf.c stays GCC's: it has inline assembly. awk's files reach
    # errno, which libsurf's errno.h declares as an int and glibc keeps per thread: for them it is spelt
    # as glibc spells it.
    R=$WORK/real
    mkdir -p "$R"
    ok=1
    # cc1obj out.o source cpp-flags...
    cc1obj() {
        o=$1; src=$2; shift 2
        if $GCC -E -P -nostdinc -U__GNUC__ -ffreestanding "$@" -I"$ROOT/user/include" "$src" -o "$o.i" \
           && "$CC1" -o "$o.s" "$o.i" 2> "$o.err" && $GCC -c -x assembler "$o.s" -o "$o"; then return 0; fi
        echo "FAIL real: cc1 does not compile $src"; head -5 "$o.err"; ok=0
    }
    NAMES="-include $ROOT/tests/host/libsurf_names.h"
    for n in string stdlib ctype time malloc strtod; do cc1obj "$R/ls_$n.o" "$ROOT/user/libsurf/$n.c" $NAMES; done
    for n in regex math getopt; do cc1obj "$R/tx_$n.o" "$ROOT/user/libsurf/$n.c" $NAMES -include "$ROOT/tests/host/text_names.h"; done
    for n in crc32 inflate deflate; do cc1obj "$R/z_$n.o" "$ROOT/user/libsurf/$n.c"; done
    for n in num parse vm lib; do cc1obj "$R/bc_$n.o" "$ROOT/user/bc/$n.c" -I"$ROOT/user/bc" -include "$ROOT/tests/host/bc_alloc.h"; done
    echo '#define errno (*__errno_location())' > "$R/errno_glibc.h"
    for f in "$ROOT"/user/awk/*.c; do
        cc1obj "$R/awk_$(basename "$f" .c).o" "$f" -I"$ROOT/tests/host/awk" -I"$ROOT/user/awk" -include "$R/errno_glibc.h" \
            -include "$ROOT/tests/host/awk_host.h"
    done
    $GCC -O1 -ffreestanding -fno-builtin -nostdinc -I"$ROOT/user/include" $NAMES -c "$ROOT/user/libsurf/printf.c" -o "$R/ls_printf.o" || ok=0
    # real name test.c objects...
    real() {
        n=$1; shift
        if $GCC -O1 -w "$@" -o "$R/$n" $LDFLAGS -lm 2> "$R/$n.err" && "$R/$n" > "$R/$n.out" 2>&1; then
            pass=$((pass + 1)); echo "cc1 real: $(tail -1 "$R/$n.out")"
        else
            echo "FAIL real: $n with objects from cc1"; head -3 "$R/$n.err"; grep -m5 FAIL "$R/$n.out"; tail -1 "$R/$n.out"; fail=$((fail + 1))
        fi
    }
    if [ $ok -eq 1 ]; then
        real test_libc tests/host/test_libc.c "$R"/ls_*.o
        real test_regex tests/host/test_regex.c "$R/tx_regex.o" "$R/ls_ctype.o" "$R/ls_string.o"
        real test_strtod tests/host/test_strtod.c "$R/ls_strtod.o" "$R/ls_printf.o" "$R/ls_ctype.o" "$R/ls_string.o"
        real test_libm tests/host/test_libm.c "$R/tx_math.o" "$R/ls_strtod.o" "$R/ls_ctype.o"
        real test_getopt tests/host/test_getopt.c "$R/tx_getopt.o" "$R/ls_string.o" "$R/ls_ctype.o"
        real test_deflate -idirafter user/include tests/host/test_deflate.c "$R"/z_*.o
        real test_bc -Iuser/bc tests/host/test_bc.c "$R"/bc_*.o
        real test_awk tests/host/test_awk.c "$R"/awk_*.o "$R/tx_regex.o" "$R/ls_ctype.o" "$R/ls_string.o"
    else
        fail=$((fail + 1))
    fi
fi
if [ $ntests -eq 0 ]; then
    # Generated programs (gen.py, by seed): initialisers of every shape (braces left out, designators nested,
    # repeated and out of order, sizes the initialiser gives) as static and as automatic objects; structures of
    # random bit-fields and members, with packed and aligned on the structure, on single members and on
    # typedefs and among a pointer's qualifiers, names in doubled parentheses (sizes, offsets, alignments,
    # bytes); integers compared with floating expressions of every shape, at run time and folded; functions
    # with a prototype and an old-style definition, called before it, after it and through a pointer;
    # functions and arrays declared again inside nested blocks, with a prototype or a size and without; one
    # function of 20,000 statements. Each must print what GCC's prints.
    PY=${PYTHON:-python3}
    if "$PY" -c 'import random' 2> /dev/null; then
        # generated mode seed count
        generated() {
            f=$WORK/gen_$1_$2
            if "$PY" "$HERE/gen.py" "$1" "$2" "$3" > "$f.c" && $GCC $CFLAGS "$f.c" -o "$f.gcc" $LDFLAGS 2> "$f.gcc.err" \
               && "$CC1" -o "$f.s" "$f.c" 2> "$f.cc1.err" && $GCC -x assembler "$f.s" -x none -o "$f.cc1" $LDFLAGS 2> "$f.as.err"; then
                "$f.gcc" > "$f.gcc.out" 2>&1
                "$f.cc1" > "$f.cc1.out" 2>&1
                if cmp -s "$f.gcc.out" "$f.cc1.out"; then pass=$((pass + 1)); return; fi
                echo "FAIL generated: gen.py $1 $2 $3 prints something else:"; diff "$f.gcc.out" "$f.cc1.out" | head -4 | cut -c1-300
            else
                echo "FAIL generated: gen.py $1 $2 $3 is not built"; head -3 "$f.gcc.err" "$f.cc1.err" "$f.as.err" 2> /dev/null
            fi
            fail=$((fail + 1))
        }
        for seed in 1 2 3 4 5 6 7 8 9 10 11 12; do
            generated init $seed 40
            generated layout $seed 40
        done
        for seed in 1 2 3 4 5 6; do
            generated cmp $seed 400
            generated kr $seed 40
            generated scope $seed 60
        done
        generated big 7 20000
    else
        echo "cc1 oracle: the generated programs are skipped: no $PY here"
    fi

    # Markers: the same sources through gcc -E without -P. What cc1 writes must not change by a byte, and its
    # messages must name the file and line the markers give (mark/main.c includes a header with a mistake).
    same=1
    for t in "$HERE"/run/*.c "$HERE"/mix/*.c; do
        n=$(basename "$t" .c)
        $GCC -E -std=c99 "$t" -o "$WORK/mark_$n.i" && "$CC1" -o "$WORK/mark_$n.s" "$WORK/mark_$n.i" 2> /dev/null \
            && $GCC -E -P -std=c99 "$t" -o "$WORK/mark_$n.p.i" && "$CC1" -o "$WORK/mark_$n.p.s" "$WORK/mark_$n.p.i" 2> /dev/null \
            && cmp -s "$WORK/mark_$n.s" "$WORK/mark_$n.p.s" || { echo "FAIL markers: $t is compiled differently with them"; same=0; }
    done
    if [ $same -eq 1 ]; then pass=$((pass + 1)); else fail=$((fail + 1)); fi
    $GCC -E -std=c99 "$HERE/mark/main.c" -o "$WORK/mark_main.i"
    "$CC1" -o "$WORK/mark_main.s" "$WORK/mark_main.i" 2> "$WORK/mark_main.err"; st=$?
    if [ $st -eq 1 ] && grep -q "mark/inc.h:4: error: 'undeclared_in_header' is not declared" "$WORK/mark_main.err" \
       && grep -q "mark/main.c:8: warning: initialisation makes a pointer from an integer" "$WORK/mark_main.err" \
       && grep -q "mark/main.c:10: error: an expression is needed" "$WORK/mark_main.err"; then
        pass=$((pass + 1))
    else
        echo "FAIL markers: status $st, and the messages are:"; cat "$WORK/mark_main.err"; fail=$((fail + 1))
    fi
fi
echo "cc1 oracle: $pass passed, $fail failed (preprocessed by gcc -E -P)"
[ $fail -eq 0 ]
