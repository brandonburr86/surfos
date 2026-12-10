#!/bin/sh
# The games pack's host tests under AddressSanitizer and UBSan (12/10/26): Snake, Sudoku, Chess and the Text
# Adventure's Z-machine, their rules and their windows on the fake desktop (tests/host/gk_fake.c) with libgui and the
# toolkit as they are. As tests/games-sanitize.sh (whose way this follows): on the Mac with clang only, never in the
# Docker image and never from `make unittest`, which builds the same tests plainly. The rules build for the Mac's
# own processor; the windows for x86_64 (under Rosetta on an arm64 Mac), as the toolkit's host build needs.
#
#   tests/games-pack-sanitize.sh [test_wsnake test_wsnake_window ...]
#
# Everything goes in a temporary folder, which is removed. Run it from the top of the worktree.
set -eu
if [ "$(uname -s)" != Darwin ]; then
    echo "games-pack-sanitize.sh: for the Mac only: sanitizer binaries are not run in the Docker image" >&2
    exit 2
fi
CC="${CC:-cc}"
OUT="$(mktemp -d "${TMPDIR:-/tmp}/games-pack-san.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
SAN="-std=gnu99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
X86="-arch x86_64"
KERN="-ffreestanding -fno-builtin -nostdinc -Iinclude -include tests/host/surf_names.h"
GK="-Itests/host/gk_shim -idirafter user/include"
GAMES="wsnake wsudoku wchess wstory"

rules() {        # a game's files without its window and main.c
    case $1 in
    wsnake) echo user/wsnake/snake.c ;;
    wsudoku) echo user/wsudoku/sudoku.c ;;
    wchess) echo user/wchess/chess.c user/wchess/engine.c ;;
    wstory) echo user/wstory/zmachine.c user/wstory/screen.c ;;
    esac
}

present=""
for g in $GAMES; do [ -d "user/$g" ] && present="$present $g"; done

# the Text Adventure's stories (tools/zstory.py), its tests' argument
python3 tools/zstory.py "$OUT/stories"

# the rules (and for the Text Adventure its screen model)
for g in $present; do
    # shellcheck disable=SC2046
    [ -f "tests/host/test_$g.c" ] && $CC $SAN -Iuser/$g "tests/host/test_$g.c" $(rules $g) -o "$OUT/test_$g"
done

# the toolkit on the fake desktop, as the Makefile's GK_HOST_OBJ has it
GKOBJ=""
for f in lib/blibc/vsnprintf.c lib/blibc/string.c lib/blibc/memory.c lib/blibc/stdlib.c lib/blibc/ctype.c \
         user/libsurf/guikit.c shell/guidraw.c driver/fbcore.c driver/font8x16.c driver/cp437.c; do
    o="$OUT/k_$(basename "$f" .c).o"
    $CC $X86 $SAN -Wno-unused-parameter -Wno-sign-compare $KERN -c "$f" -o "$o"
    GKOBJ="$GKOBJ $o"
done
for f in user/libsurf/gui.c user/libsurf/gk*.c tests/host/gk_fake.c; do
    o="$OUT/g_$(basename "$f" .c).o"
    $CC $X86 $SAN -Wno-unused-parameter -Wno-sign-compare $GK -c "$f" -o "$o"
    GKOBJ="$GKOBJ $o"
done
for g in $present; do
    [ -f "tests/host/test_${g}_window.c" ] || continue
    files=""
    if [ -f "user/$g/files.c" ]; then          # its files, with the file calls that fail on request
        $CC $X86 $SAN $GK -Iuser/$g -Iuser/bin -include tests/host/wpaint_host.h -c "user/$g/files.c" \
            -o "$OUT/${g}_files.o"
        files="$OUT/${g}_files.o"
    fi
    # shellcheck disable=SC2046,SC2086
    $CC $X86 $SAN $GK -Iuser/$g -Itests/host "tests/host/test_${g}_window.c" user/$g/window.c $(rules $g) $files \
        $GKOBJ -o "$OUT/test_${g}_window"
done

default=""
for g in $present; do
    [ -x "$OUT/test_$g" ] && default="$default test_$g"
    [ -x "$OUT/test_${g}_window" ] && default="$default test_${g}_window"
done
status=0
for t in ${*:-$default}; do
    case $t in test_wstory*) arg="$OUT/stories" ;; *) arg="" ;; esac
    # shellcheck disable=SC2086
    perl -e 'alarm 300; exec @ARGV' "$OUT/$t" $arg || status=1
done
exit $status
