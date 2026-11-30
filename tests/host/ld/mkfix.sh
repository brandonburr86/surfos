#!/bin/sh
# Makes the files of tests/host/ld/fix/ from tests/host/ld/src/ (11/22/26, the C toolchain, track ld).
#
#   sh tests/host/ld/mkfix.sh OUT-DIR      from the repository's top, where GCC and GNU's binutils make i386 code:
#                                          the build's Docker image. devenv has the tree in its volume, so on the Mac:
#   docker run --rm -i --platform linux/amd64 -v surfos-tc-ld:/surfos -w /surfos surfos-modern-toolchain \
#       sh tests/host/ld/mkfix.sh - | tar -C tests/host/ld -xf -            ("-": the fix/ folder as a tar on stdout)
#
# The objects are GCC's with the flags SurfOS's programs are built with (the Makefile's USER_CFLAGS), the archives
# GNU ar's, and each *.gnu is the program GNU's ld links with user/user.ld from copies of the objects whose string
# sections have their merge marks taken off (elfcmp.py says why). Names end in .obj, .lib and .gnu because the
# repository ignores *.o and the tools here go by what a file holds, not by its name. Nothing is run by make: the
# files are kept in the repository so that the tests run where there is no GNU ld for the i386 (the Mac), and
# oracle.py checks them against GNU's tools again wherever those are.
# rootfs/share/ld/ has copies of three of them, s_start.obj, s_main.obj and libsay.lib as start.obj, main.obj and
# libsay.a: what the smoke test's block links on SurfOS (tools/qemu-run.py, "echo tc-ld"). oracle.py checks that the
# copies are the same bytes.
set -e
SRC=tests/host/ld/src
OUT="$1"
[ -n "$OUT" ] || { echo "usage: sh tests/host/ld/mkfix.sh OUT-DIR | -" >&2; exit 2; }
TAR=
if [ "$OUT" = - ]; then TAR=1; OUT="$(mktemp -d)/fix"; fi
W="$(mktemp -d)"
mkdir -p "$OUT"
exec 3>&1 1>&2

CF="-m32 -march=i486 -ffreestanding -fno-builtin -nostdlib -nostdinc -fno-pie -fno-pic -fno-stack-protector
    -fno-asynchronous-unwind-tables -fcf-protection=none -fno-strict-aliasing -fno-omit-frame-pointer -Wall
    -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns"
AF="-m32 -ffreestanding -nostdlib -fno-pie"

for f in m_main m_util l_a l_b l_c l_unused a_very_long_member_name_indeed e_undef e_dup e_tls s_main s_unused; do
    gcc $CF -O2 -c $SRC/$f.c -o $W/$f.o
done
gcc $CF -O2 -g -c $SRC/m_util.c -o $W/m_util.o                                  # one object with debug sections
gcc -m32 -march=i486 -ffreestanding -fno-builtin -nostdlib -nostdinc -fno-pie -fno-pic -fno-stack-protector \
    -fno-asynchronous-unwind-tables -fcf-protection=none -O0 -c $SRC/m_strong.c -o $W/m_strong.o     # plain sections
for f in start m_asm o_start o_body o_more c_body c_more e_got e_group n_start x_a x_b x_c x_d x_e x_f s_start s_say \
         x_pa x_pb x_z8 k_main k_def k_weak k_common k_user k_start b_tab \
         q_main q_strfn q_kinds q_tn q_do q_df q_ab q_start q_tent q_def q_m3 q_f q_gap q_wx q_rz \
         r_wn r_wu r_wd r_def r_xc r_xcu r_udef r_mr r_wref r_wdef r_m r_ifn r_u r_u2 r_u3 r_u4 r_al; do
    gcc $AF -c $SRC/$f.S -o $W/$f.o
done
gcc -m64 -ffreestanding -fno-pie -c $SRC/l_unused.c -o $W/e_x64.o               # an object for another machine

( cd $W && ar rcsD liba1.a l_a.o l_unused.o l_c.o a_very_long_member_name_indeed.o \
        && ar rcsD liba2.a l_unused.o l_b.o \
        && printf 'a text file in a library\n' > notes.txt && printf 'odd' > odd.txt \
        && ar rcsD mixed.a notes.txt l_a.o odd.txt a_very_long_member_name_indeed.o \
        && ar rcSD noindex.a l_a.o l_unused.o l_c.o a_very_long_member_name_indeed.o \
        && cp s_say.o say.o && cp s_unused.o unused.o && ar rcsD libsay.a unused.o say.o && rm say.o unused.o \
        && ar rcsD libk.a k_weak.o k_common.o k_def.o && ar rcsD libstart.a l_unused.o k_start.o \
        && ar rcsD libfn.a q_strfn.o && ar rcsD libkinds.a q_tn.o q_do.o q_df.o q_ab.o \
        && ar rcsD libdef.a q_def.o && ar rcsD libdf.a q_def.o q_f.o && ar rcsD libf.a q_f.o \
        && ar rcsD libempty.a \
        && ar rcsD libw1.a r_def.o r_xc.o && ar rcsD libw2.a r_def.o r_xcu.o r_udef.o && ar rcsD libw3.a r_xc.o r_def.o \
        && ar rcsD libs1.a r_def.o r_wref.o r_xc.o && ar rcsD libs2.a r_wref.o r_def.o r_xc.o \
        && ar rcsD libs3.a r_def.o r_wdef.o r_xc.o && ar rcsD libs4.a r_wdef.o r_def.o r_xc.o \
        && ar rcsD libifn.a r_ifn.o )

# what GNU's ld is given: the same files with the merge marks off
mkdir $W/g
for f in $W/*.o $W/*.a; do
    objcopy --set-section-flags '.rodata*=alloc,readonly,data' $f $W/g/$(basename $f) 2> /dev/null ||
        cp $f $W/g/$(basename $f)               # (text members; an archive with nothing in it)
done
G=$W/g
LD="ld -m elf_i386 -nostdlib -T user/user.ld"
MULTI="$G/start.o $G/m_main.o $G/m_util.o $G/m_strong.o $G/m_asm.o --start-group $G/liba1.a $G/liba2.a --end-group"
$LD --gc-sections -o $OUT/multi-gc.gnu $MULTI
$LD -o $OUT/multi-all.gnu $MULTI
$LD --gc-sections -e other_entry -o $OUT/multi-entry.gnu $MULTI
$LD --gc-sections -s -o $OUT/multi-strip.gnu $MULTI
$LD --gc-sections -o $OUT/orphans-gc.gnu $G/o_start.o $G/o_body.o $G/o_more.o 2> /dev/null
$LD -o $OUT/orphans-all.gnu $G/o_start.o $G/o_body.o $G/o_more.o 2> /dev/null         # (a warning: one RWX page)
$LD --gc-sections -o $OUT/commons.gnu $G/o_start.o $G/c_body.o $G/c_more.o 2> /dev/null
ld -m elf_i386 -nostdlib -T $SRC/names.ld -o $OUT/names.gnu $G/n_start.o
$LD --gc-sections -o $OUT/say.gnu $G/s_start.o $G/s_main.o $G/libsay.a        # the smoke test's program
$LD -o $OUT/pad-a.gnu $G/x_pa.o $G/x_z8.o 2> /dev/null                         # an empty, aligned .bss: kept as padding,
$LD -o $OUT/pad-b.gnu $G/x_pb.o $G/x_z8.o 2> /dev/null                         # and left out unpadded
$LD -o $OUT/pull.gnu $G/k_main.o $G/libk.a                                     # a member taken for a common symbol
$LD -o $OUT/entry.gnu $G/k_user.o $G/libstart.a                                # the start file from a library
$LD -o $OUT/entry-first.gnu $G/libstart.a $G/k_user.o
$LD -o $OUT/biased.gnu $G/b_tab.o                                              # symbols outside their section
# a common symbol and the libraries (11/26/26): never a function's member; never a library read before it
$LD -o $OUT/com-fn.gnu $G/q_main.o $G/libfn.a
$LD -o $OUT/com-kinds.gnu $G/q_kinds.o $G/libkinds.a 2> /dev/null              # (warnings: the alignments)
$LD -o $OUT/lib-early.gnu $G/q_start.o $G/libdef.a $G/q_tent.o
$LD -o $OUT/lib-late.gnu $G/q_start.o $G/q_tent.o $G/libdef.a
$LD -o $OUT/lib-same.gnu $G/q_m3.o $G/libdf.a
$LD -o $OUT/lib-before.gnu $G/q_m3.o $G/libdef.a $G/libf.a
$LD -o $OUT/lib-empty.gnu $G/q_start.o $G/libempty.a                           # a library with nothing in it (libm.a)
# a name that is new, weakly referred to or weakly defined when a library's member makes it a common symbol
# (11/30/26): three rows by three libraries, and the weak name from the library's own member in four orders
for row in n u d; do
    for k in 1 2 3; do $LD -o $OUT/weak-$row$k.gnu $G/r_w$row.o $G/libw$k.a 2> /dev/null; done
done
for k in 1 2 3 4; do $LD -o $OUT/same-$k.gnu $G/r_mr.o $G/libs$k.a 2> /dev/null; done
$LD -o $OUT/com-ifunc.gnu $G/r_m.o $G/libifn.a                                 # an indirect function is no data
# common symbols under --gc-sections: only what something kept refers to
$LD --gc-sections -o $OUT/gc-unused.gnu $G/r_u.o
$LD --gc-sections -o $OUT/gc-commons.gnu $G/r_u4.o $G/r_u2.o $G/r_u3.o
$LD -o $OUT/balign.gnu $G/r_al.o                                               # sh_addralign of a .bss at 0x...10
# corners of the layout, each held to GNU's ld
$LD -o $OUT/gap.gnu $G/q_gap.o                                                 # a hole of whole pages: two headers
$LD -o $OUT/wcode.gnu $G/q_wx.o 2> /dev/null                                   # writable code: with the data
$LD -o $OUT/rozero.gnu $G/q_rz.o                                               # read-only zeroes: after .bss
for c in a b c d e f; do                        # one object each: which of user.ld's sections are empty
    $LD -o $OUT/edge-$c.gnu $G/x_$c.o 2> /dev/null
done

# a real SurfOS program, when the tree has been built: hello with the members of libsurf.a it takes and two it
# does not, their debug sections off to keep the files small (hello.o keeps its own)
B=build/O2/user
if [ -f $B/lib/libsurf.a ] && [ -f $B/obj/hello.o ]; then
    mkdir $W/s && ( cd $W/s && ar x /surfos/$B/lib/libsurf.a 2>/dev/null || ar x "$OLDPWD/$B/lib/libsurf.a" )
    for m in malloc stdio stdlib string syscalls printf env ctype getopt; do
        objcopy --strip-debug $W/s/$m.o
    done
    ( cd $W/s && ar rcsD ../libmini.a ctype.o malloc.o stdio.o stdlib.o getopt.o string.o syscalls.o printf.o env.o )
    cp $B/lib/crt0.o $W/crt0.o
    cp $B/obj/hello.o $W/hello.o
    for f in crt0.o hello.o libmini.a; do
        objcopy --set-section-flags '.rodata*=alloc,readonly,data' $W/$f $G/$f
    done
    $LD --gc-sections -S -o $OUT/hello.gnu $G/crt0.o $G/hello.o $G/libmini.a
else
    echo "mkfix: no $B/lib/libsurf.a: hello.gnu, crt0.obj, hello.obj and libmini.lib are not made" >&2
fi

for f in $W/*.o; do cp $f $OUT/$(basename $f .o).obj; done
for f in $W/*.a; do cp $f $OUT/$(basename $f .a).lib; done

# what GNU's nm prints, for nm's tests
for f in m_main.obj m_asm.obj c_body.obj b_tab.obj liba1.lib multi-gc.gnu; do
    LC_ALL=C nm $OUT/$f > $OUT/$f.nm
    LC_ALL=C nm -g $OUT/$f > $OUT/$f.nm-g
    LC_ALL=C nm -u $OUT/$f > $OUT/$f.nm-u
    LC_ALL=C nm -n $OUT/$f > $OUT/$f.nm-n
done
chmod 644 $OUT/*                                # nothing here is run: SurfOS runs the programs, not the host
ls -l $OUT
du -sk $OUT
if [ -n "$TAR" ]; then tar -C "$(dirname $OUT)" -cf - fix >&3; fi
