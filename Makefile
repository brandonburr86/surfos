# SurfOS top-level Makefile
# (C)2004 Brandon Burr. Rebuilt 2026 for a current GCC / binutils / NASM toolchain:
# one non-recursive Makefile replaces the per-directory ones (see docs/ROADMAP.md, Phase 0).
#
#   make              build $(KERNEL)            (O=2 for an optimised build)
#   make run          boot it in QEMU on this terminal: serial console, Ctrl-A x quits
#   make run-vga      same with a VGA window (needs a display); serial on the terminal
#   make test         boot headless and run the smoke test over the serial console
#   make test-all     smoke test at -O0 and -O2
#   make test-tcp     TCP against hand-made segments on a raw link (tools/qemu-tcp.py; the smoke test runs it too)
#   make unittest     host-side unit tests for blibc (formatter, strings) and pure kernel code (mkfs, the block cache and FAT too)
#   make debug        boot paused with the gdb stub on :1234
#   make iso          bootable ISO via grub-mkrescue (grub-pc-bin, xorriso, mtools)
#   make images       build/images/test.img (MBR + FAT) and initrd.tar (rootfs/), used by run and test
#   make usb-image    build/usb/surfos-ideapad-15iil05.img: GPT + FAT32 + GRUB for UEFI (docs/USB-BOOT.md), and
#                     build/usb/stick/: the same files to copy onto a FAT32 stick instead (tools/stick.py)
#   make test-usb     boot that exact image under QEMU + OVMF from an emulated USB stick and test it
#   make test-devloop the development loop's host side: tools/devloop.py, the data stick image, the build id
#   make clean

O         ?= 0
BUILD     ?= build/O$(O)
KERNEL     = $(BUILD)/surfos.bin
ISO        = $(BUILD)/surfos.iso
IMAGES     = build/images
DISKIMG    = $(IMAGES)/test.img
INITRD     = $(IMAGES)/initrd.tar
FOREIGNIMG = $(IMAGES)/foreign-fat32.img
DISK_FILES = README rootfs/motd docs/README.md $(BUILD)/user/bin/hello
ROOTFS_FILES = $(shell find rootfs -type f 2>/dev/null)
# ---- TC=surf: its folders (11/30/26, the C toolchain, track rt, stage 2) ----------------------------------------
# make TC=surf builds into folders of its own, so that a tree whose programs SurfOS's own toolchain made and a
# normal one never share an object or an image. The switch itself is the other block marked "TC=surf", below the
# last "USER_PROGS +="; this has to stand here, before the first rule names $(BUILD). tests/cc/test_tcsurf.py cuts
# both blocks out by their marker lines and holds make to the same commands without them.
ifeq ($(TC),surf)
ifeq ($(origin BUILD),file)
BUILD      = build/surf/O$(O)
endif
IMAGES     = build/surf/images
endif
# ---- (the end of TC=surf's block) ------------------------------------------------------------------------------
# user programs (roadmap P2): static ELF at 0x40000000 linked with libsurf.a, the user C library
# (10/5/26). Programs see only user/include, never the kernel's headers; the library also finds
# the system call numbers in include/surfos/syscall.h (-idirafter). Sections per function and
# --gc-sections keep each program to what it uses. 10/25/26 (L10-L13): programs have the FPU (the kernel keeps
# each one's registers, kernel/fpu.c), so the kernel's -mno-80387 is not theirs; libsurf and the programs stay i486
# code (x87). A program may opt into SSE2 with flags of its own, for example
#   $(BUILD)/user/obj/NAME.o: USER_CFLAGS += -march=pentium4 -msse2 -mfpmath=sse
# (main is called with a 16-aligned stack, user/libsurf/crt0.S); such a program needs a CPU with SSE2.
USER_CFLAGS  = $(filter-out -Iinclude -mno-80387,$(CFLAGS)) -Iuser/include -ffunction-sections -fdata-sections \
               -fno-tree-loop-distribute-patterns
USER_LIB_CFLAGS = $(USER_CFLAGS) -idirafter include
USER_LIB_SRC = $(wildcard user/libsurf/*.c)
USER_LIB_OBJ = $(USER_LIB_SRC:%.c=$(BUILD)/user/lib/%.o)
USER_LIB     = $(BUILD)/user/lib/libsurf.a
USER_CRT0    = $(BUILD)/user/lib/crt0.o
USER_PROGS   = hello crash cat ls count sh echo cp mv rm mkdir rmdir touch df wc head hexdump fstest edit pagetest surfsh kcmdtest nettest \
               telnetd
USER_BINS    = $(USER_PROGS:%=$(BUILD)/user/bin/%)
USER_PROGS  += ptytest       # 10/6/26 (the telnet server): pseudo-terminals, poll, procinfo, detach, /dev/kmsg
USER_PROGS  += files         # text file browser, independent of the web browser
USER_PROGS  += undertow      # 10/11/26: the web browser, a program of several files in user/undertow/
USER_PROGS  += rx            # 10/9/26 (the development loop): one file from the network, for tools/devloop.py
USER_PROGS  += httpd         # 10/17/26: the web server, a program of several files in user/httpd/
USER_PROGS  += pipetest      # 10/24/26 (pipelines and scripting): the kernel's pipes from user space
USER_PROGS  += env           # 10/24/26: the environment, or a program run with a changed one
USER_PROGS  += grep sort uniq tail tee tr seq   # 10/25/26: the filters a pipeline wants (user/bin/lineutil.h)
USER_PROGS  += ftpd          # 10/24/26: the file transfer server, a program of several files in user/ftpd/
USER_PROGS  += nc            # 10/24/26: the netcat of SurfOS: connections by hand, files to and from nc elsewhere
USER_PROGS  += fetch         # 10/25/26: files from the web, http:// and https:// (Undertow's transport), user/fetch/
USER_PROGS  += fputest       # 10/25/26 (robustness): a program's floating point, and two programs' at once
USER_PROGS  += wintest       # 10/25/26: the window calls from user space (surfos/win.h)
USER_PROGS  += wdemo         # 10/25/26: a window through libgui (gui.h)
USER_PROGS  += wcalc         # 10/25/26: the desktop's Calculator as a program
USER_PROGS  += memhog        # 10/25/26 (robustness): a program that takes all the memory it can
USER_PROGS  += toobig        # 10/25/26 (the review of B1): a program too big to load under QEMU (init retries it)
USER_PROGS  += less          # 10/25/26 (track A, A9): a file or a pipeline's text a screenful at a time
USER_PROGS  += find du xargs cut sha256sum      # 10/25/26 (track A, A9); sha256sum links Mbed TLS (below)
USER_PROGS  += wclock        # 10/26/26 (stage C12): the desktop's Clock as a program, user/wclock/
USER_PROGS  += wcharmap      # 10/26/26 (stage C12): the desktop's Character Map as a program, user/wcharmap/
USER_PROGS  += wundertow     # 10/25/26: the web browser in a window, a program of several files in user/wundertow/
USER_PROGS  += gzip gunzip zcat       # 11/01/26 (the command-line suite): one tool with three mains, user/gzip/
USER_PROGS  += tar                    # 11/01/26: user/tar/
USER_PROGS  += unzip                  # 11/01/26: user/unzip/
USER_PROGS  += top watch man # 11/01/26 (the command-line suite, track sys): rootfs/man/ is the manual
USER_PROGS  += bc            # 11/01/26 (the command-line suite, track lang): the calculator, user/bc/
USER_PROGS  += awk           # 11/01/26 (the command-line suite, track lang): the language, user/awk/
USER_PROGS  += libtest       # 11/01/26 (the command-line suite, track text): libsurf's regex, numbers, math, commands
USER_PROGS  += sed           # 11/01/26 (the command-line suite, track text): the stream editor
USER_PROGS  += diff patch cmp comm join paste fold nl rev basename dirname od base64 strings file tree cal   # 11/01/26 (the command-line suite, track diff)
USER_PROGS  += telnet        # 11/01/26 (the command-line suite, track net): the telnet client, user/telnet/
USER_PROGS  += ftp           # 11/01/26 (the command-line suite, track net): the ftp client, user/ftp/
USER_PROGS  += wview         # 11/05/26 (the desktop applications, track img): the Image Viewer as a program, user/wview/
# wview: the Image Viewer, its model host-tested (tests/host/test_wview.c), its pictures libsurf's (image.h). Its rules
# follow wcharmap's, after all:, so that they cannot be make's default goal
WVIEW_SRC    = $(wildcard user/wview/*.c)
WVIEW_OBJ    = $(WVIEW_SRC:user/wview/%.c=$(BUILD)/user/wview/%.o)
USER_PROGS  += wsheet        # 11/05/26 (the desktop applications, track sheet): the Spreadsheet, user/wsheet/
# wsheet, the Spreadsheet (11/05/26): user/wsheet/, its model and its window host-tested (tests/host/test_wsheet.c,
# test_wsheet_win.c). Its doubles are SSE2's, as the comment above USER_CFLAGS lets a program have them, so that it
# computes the very bits its host tests check, at -O0 and -O2 alike; -Iuser/bin for saveutil.h
WSHEET_SRC    = $(wildcard user/wsheet/*.c)
WSHEET_OBJ    = $(WSHEET_SRC:user/wsheet/%.c=$(BUILD)/user/wsheet/%.o)
$(BUILD)/user/wsheet/%.o: user/wsheet/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -march=pentium4 -msse2 -mfpmath=sse -Iuser/bin -c $< -o $@
$(BUILD)/user/bin/wsheet: $(WSHEET_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WSHEET_OBJ) $(USER_LIB)
-include $(WSHEET_OBJ:.o=.d)
USER_PROGS  += wchat         # 11/05/26 (the desktop applications, track chat): Chat, an IRC client in a window
# wchat, Chat (11/05/26): user/wchat/, its model host-tested against hostile servers (tests/host/test_wchat.c) and its
# window on the fake desktop (tests/host/test_wchatwin.c); of Undertow the URLs, the settings, the helpers and the
# transport with its TLS, for its helper's connection, linked as fetch links them (Mbed TLS before libsurf: its
# prerequisite is below Mbed TLS's rules)
WCHAT_SRC     = $(wildcard user/wchat/*.c)
WCHAT_OBJ     = $(WCHAT_SRC:user/wchat/%.c=$(BUILD)/user/wchat/%.o)
WCHAT_UT_OBJ  = $(addprefix $(BUILD)/user/undertow/,url.o config.o util.o transport.o tls_platform.o)
$(BUILD)/user/wchat/%.o: user/wchat/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/undertow -c $< -o $@
$(BUILD)/user/bin/wchat: $(WCHAT_OBJ) $(WCHAT_UT_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WCHAT_OBJ) $(WCHAT_UT_OBJ) \
		$(MBEDTLS_LIB) $(UT_LIBGCC) $(USER_LIB)
-include $(WCHAT_OBJ:.o=.d)
USER_PROGS  += wmines wsolitaire wswell   # 11/05/26 (the desktop applications, track games): Mines, Solitaire, Swell
# the games (11/05/26): each a program of several files in its folder (its rules, its window's model, its window and
# main.c), linked with libsurf and its toolkit (gk.h); their models and windows host-tested (unittest-games, below)
WMINES_OBJ     = $(patsubst user/wmines/%.c,$(BUILD)/user/wmines/%.o,$(wildcard user/wmines/*.c))
WSOLITAIRE_OBJ = $(patsubst user/wsolitaire/%.c,$(BUILD)/user/wsolitaire/%.o,$(wildcard user/wsolitaire/*.c))
WSWELL_OBJ     = $(patsubst user/wswell/%.c,$(BUILD)/user/wswell/%.o,$(wildcard user/wswell/*.c))
$(BUILD)/user/wmines/%.o: user/wmines/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/wsolitaire/%.o: user/wsolitaire/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/wswell/%.o: user/wswell/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/wmines: $(WMINES_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WMINES_OBJ) $(USER_LIB)
$(BUILD)/user/bin/wsolitaire: $(WSOLITAIRE_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WSOLITAIRE_OBJ) $(USER_LIB)
$(BUILD)/user/bin/wswell: $(WSWELL_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WSWELL_OBJ) $(USER_LIB)
-include $(WMINES_OBJ:.o=.d) $(WSOLITAIRE_OBJ:.o=.d) $(WSWELL_OBJ:.o=.d)
USER_PROGS  += wsnake wsudoku wchess wstory   # 12/10/26 (the games pack): Snake, Sudoku, Chess, the Text Adventure
# the games pack (12/10/26), as the games above: each a folder of its rules (or its machine) and its window on gk.h, with
# main.c; the Text Adventure's files.c replaces a saved game through user/bin/saveutil.h. Host-tested by unittest-gamespack
GAMESPACK      = wsnake wsudoku wchess wstory
GAMESPACK_OBJ  = $(foreach g,$(GAMESPACK),$(patsubst user/$(g)/%.c,$(BUILD)/user/$(g)/%.o,$(wildcard user/$(g)/*.c)))
define GAMESPACK_RULES
$(BUILD)/user/$(1)/%.o: user/$(1)/%.c
	@mkdir -p $$(dir $$@)
	@echo "UCC  $$<"
	$$(Q)$$(CC) $$(USER_CFLAGS) -Iuser/bin -c $$< -o $$@
$(BUILD)/user/bin/$(1): $$(filter $(BUILD)/user/$(1)/%,$$(GAMESPACK_OBJ)) $$(USER_CRT0) $$(USER_LIB) user/user.ld
	@mkdir -p $$(dir $$@)
	@echo "ULD  $$@"
	$$(Q)$$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $$@ $$(USER_CRT0) \
	    $$(filter $(BUILD)/user/$(1)/%,$$(GAMESPACK_OBJ)) $$(USER_LIB)
endef
$(foreach g,$(GAMESPACK),$(eval $(call GAMESPACK_RULES,$(g))))
-include $(GAMESPACK_OBJ:.o=.d)
USER_PROGS  += wsettings     # 11/05/26 (the desktop applications, track settings): Settings, user/wsettings/
# wsettings, Settings (11/05/26): user/wsettings/, its model host-tested (tests/host/test_wsettings.c) and its window on
# the fake desktop (tests/host/test_wsettings_win.c); its kernel side is kernel/netctl.c, SYS_netctl (surfos/netctl.h)
WSETTINGS_SRC = $(wildcard user/wsettings/*.c)
WSETTINGS_OBJ = $(WSETTINGS_SRC:user/wsettings/%.c=$(BUILD)/user/wsettings/%.o)
$(BUILD)/user/wsettings/%.o: user/wsettings/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/wsettings: $(WSETTINGS_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WSETTINGS_OBJ) $(USER_LIB)
-include $(WSETTINGS_OBJ:.o=.d)
USER_PROGS  += wpaint        # 11/05/26 (the desktop applications, track paint): Paint, user/wpaint/
# wpaint, Paint (11/05/26): user/wpaint/, its model, files and window host-tested (tests/host/test_wpaint*.c); its files
# through libsurf's pictures (image.h) and saveutil.h (-Iuser/bin)
WPAINT_SRC    = $(wildcard user/wpaint/*.c)
WPAINT_OBJ    = $(WPAINT_SRC:user/wpaint/%.c=$(BUILD)/user/wpaint/%.o)
$(BUILD)/user/wpaint/%.o: user/wpaint/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/bin -c $< -o $@
$(BUILD)/user/bin/wpaint: $(WPAINT_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WPAINT_OBJ) $(USER_LIB)
-include $(WPAINT_OBJ:.o=.d)
USER_PROGS  += wcode         # 11/05/26 (the desktop applications, track code): the Code Editor, user/wcode/
# wcode, the Code Editor (11/05/26): user/wcode/. Its model is host-tested (tests/host/test_wcode.c), its files on the
# simulated file system (test_wcode_save.c), its window on the toolkit's fake desktop (test_wcode_win.c); saveutil.h
# is user/bin's
WCODE_SRC    = $(wildcard user/wcode/*.c)
WCODE_OBJ    = $(WCODE_SRC:user/wcode/%.c=$(BUILD)/user/wcode/%.o)
$(BUILD)/user/wcode/%.o: user/wcode/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/bin -c $< -o $@
$(BUILD)/user/bin/wcode: $(WCODE_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WCODE_OBJ) $(USER_LIB)
-include $(WCODE_OBJ:.o=.d)
USER_PROGS  += wkit          # 11/05/26 (the desktop applications, track kit): every widget of libgui's toolkit
USER_PROGS  += cc            # 11/22/26 (the C toolchain, track driver): the C compiler, user/cc/driver/
# cc (11/22/26, docs/superpowers/plans/2026-11-22-c-toolchain-driver.md): the toolchain's four stages in one program.
# driver.c is cc without a system call, host-tested by tests/host/test_driver.c; main.c is all that opens a file.
# The stages are the libraries of user/cc/cpp, cc1, as and ld (each track's own list of them: TCCC_STAGES is those
# lists in one place) and what they share (tcbuf.c, tcfile.c), built here into objects of cc's own under
# $(BUILD)/user/cc/driver/, so that this block needs no other track's rule or variable. libcc.a is named by its
# path (the rule that makes it is track rt's, further down): the compiler divides 64-bit numbers.
TCCC_STAGES   = $(addprefix cpp/,lex.c cpp.c direct.c macro.c expr.c) \
                $(patsubst user/cc/%,%,$(filter-out user/cc/cc1/main.c,$(wildcard user/cc/cc1/*.c))) \
                $(patsubst user/cc/%,%,$(filter-out user/cc/as/main.c,$(wildcard user/cc/as/*.c))) \
                $(addprefix ld/,link.c output.c elfread.c archive.c)
TCCC_OBJ      = $(addprefix $(BUILD)/user/cc/driver/,driver/main.o driver/driver.o tcbuf.o tcfile.o $(TCCC_STAGES:.c=.o))
$(BUILD)/user/cc/driver/%.o: user/cc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/cc -c $< -o $@
$(BUILD)/user/bin/cc: $(TCCC_OBJ) $(USER_CRT0) $(USER_LIB) $(BUILD)/user/lib/libcc.a user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TCCC_OBJ) $(USER_LIB) \
	    $(BUILD)/user/lib/libcc.a
-include $(TCCC_OBJ:.o=.d)
# 11/22/26 (the C toolchain, track rt): libcc.a, the compiler's run-time library (user/cc/rt/): the 64-bit divisions,
# which cc1 and GCC both call by libgcc's names. Built by GCC for now, and written in the language cc1 takes. It is
# made beside libsurf.a and crt0.o: build/O<level>/user/lib/ holds what a program is linked against.
TC_RT_SRC     = $(wildcard user/cc/rt/*.c)
TC_RT_OBJ     = $(TC_RT_SRC:user/cc/rt/%.c=$(BUILD)/user/cc/rt/%.o)
USER_LIBCC    = $(BUILD)/user/lib/libcc.a
$(BUILD)/user/cc/rt/%.o: user/cc/rt/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(USER_LIBCC): $(TC_RT_OBJ)
	@mkdir -p $(dir $@)
	@echo "AR   $@"
	$(Q)rm -f $@ && $(AR) rcs $@ $(TC_RT_OBJ)
-include $(TC_RT_OBJ:.o=.d)
# 11/22/26 (the C toolchain, track rt): setjmp() and longjmp() (setjmp.h) are an assembly file among libsurf's objects,
# which the wildcard of .c files above does not find. 11/30/26 (stage 2): so are the system call itself (sysgate.S,
# surf_syscall(): every wrapper of syscalls.c goes through it) and the 64-by-32 division SurfOS's own compiler calls
# where GCC has a line of inline assembly (divl.S), so that no file of libsurf needs GCC.
USER_LIB_ASM  = setjmp sysgate divl
USER_LIB_OBJ += $(USER_LIB_ASM:%=$(BUILD)/user/lib/user/libsurf/%.o)
$(USER_LIB_ASM:%=$(BUILD)/user/lib/user/libsurf/%.o): $(BUILD)/user/lib/user/libsurf/%.o: user/libsurf/%.S
	@mkdir -p $(dir $@)
	@echo "UAS  $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@
# 11/22/26 (the C toolchain, track rt): the sysroot, what a program built on SurfOS is compiled and linked against,
# in both initrds (initrd_sysroot, in their rules below): /initrd/include, all of user/include made to stand by itself
# (tools/mkimage.py headers: a header that only passes on to the kernel's own file gets its text), and /initrd/lib:
# libsurf.a, crt0.o and libcc.a without GCC's debug information, which SurfOS's toolchain neither reads nor writes
# and which is more than half their bytes. A copy is stripped; the build's own files keep theirs. The first program
# to build there and its makefile are rootfs/share/cc/. 11/25/26: and libm.a, an archive with nothing in it: the
# mathematical functions are in libsurf.a, and every makefile written for another system says -lm, which cc must
# find a library for (rootfs/share/cc/README).
OBJCOPY       = objcopy
USER_LIBM     = $(BUILD)/user/lib/libm.a
SYSROOT_LIBS  = $(USER_LIB) $(USER_CRT0) $(USER_LIBCC)
SYSROOT_FILES = $(SYSROOT_LIBS) $(USER_LIBM) $(shell find user/include -type f 2>/dev/null)
define initrd_sysroot
mkdir -p $(1)/lib && $(PYTHON) tools/mkimage.py headers $(1)/include user/include > /dev/null && \
for f in $(SYSROOT_LIBS); do $(OBJCOPY) --strip-debug $$f $(1)/lib/$$(basename $$f) || exit 1; done && \
cp $(USER_LIBM) $(1)/lib/
endef
$(USER_LIBM):
	@mkdir -p $(dir $@)
	@echo "AR   $@"
	$(Q)rm -f $@ && $(AR) rcs $@
USER_PROGS  += ld ar nm      # 11/22/26 (the C toolchain, track ld): the linker, libraries of objects, symbol lists
# ld, ar and nm (11/22/26, docs/superpowers/plans/2026-11-22-c-toolchain-ld.md): user/cc/ld/. The linker (link.c,
# output.c), the ELF reader (elfread.c), the archives (archive.c) and nm's listing (nmlist.c) are libraries without a
# system call, host-tested by tests/host/test_ld.c; the three mains and ldio.c are all that touches a file (-Iuser/bin
# for saveutil.h). Each track of the toolchain builds its own objects of what the stages share (user/cc/tcbuf.c,
# tcfile.c), here as tc_tcbuf.o and tc_tcfile.o.
TCLD_LIB      = link.o output.o elfread.o archive.o tc_tcbuf.o
TCLD_IO       = ldio.o tc_tcfile.o
TCLD_OBJ      = $(addprefix $(BUILD)/user/cc/ld/,ldmain.o armain.o nmmain.o nmlist.o $(TCLD_LIB) $(TCLD_IO))
$(BUILD)/user/cc/ld/%.o: user/cc/ld/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/bin -c $< -o $@
$(BUILD)/user/cc/ld/tc_%.o: user/cc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/ld: $(addprefix $(BUILD)/user/cc/ld/,ldmain.o $(TCLD_LIB) $(TCLD_IO)) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) \
	    $(addprefix $(BUILD)/user/cc/ld/,ldmain.o $(TCLD_LIB) $(TCLD_IO)) $(USER_LIB)
$(BUILD)/user/bin/ar: $(addprefix $(BUILD)/user/cc/ld/,armain.o archive.o elfread.o tc_tcbuf.o $(TCLD_IO)) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) \
	    $(addprefix $(BUILD)/user/cc/ld/,armain.o archive.o elfread.o tc_tcbuf.o $(TCLD_IO)) $(USER_LIB)
$(BUILD)/user/bin/nm: $(addprefix $(BUILD)/user/cc/ld/,nmmain.o nmlist.o archive.o elfread.o tc_tcbuf.o $(TCLD_IO)) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) \
	    $(addprefix $(BUILD)/user/cc/ld/,nmmain.o nmlist.o archive.o elfread.o tc_tcbuf.o $(TCLD_IO)) $(USER_LIB)
-include $(TCLD_OBJ:.o=.d)
USER_PROGS  += as            # 11/22/26 (the C toolchain, track as): the assembler, user/cc/as/
# as, AT&T i386 assembly into ELF32 objects (11/22/26, the C toolchain's track as: docs/superpowers/plans/
# 2026-11-22-c-toolchain-as.md). user/cc/as/ is the stage as a library, as_run() of user/cc/tc.h, with no system call
# in it, and main.c the program; tcbuf.c and tcfile.c are the toolchain's shared pieces, built here into objects of
# as's own. The host builds are by unittest-tc-as, below.
TC_AS_SRC     = $(wildcard user/cc/as/*.c)
TC_AS_LIB     = $(filter-out user/cc/as/main.c,$(TC_AS_SRC)) user/cc/tcbuf.c
TC_AS_OBJ     = $(TC_AS_SRC:user/cc/as/%.c=$(BUILD)/user/cc/as/%.o) $(BUILD)/user/cc/as/tc_tcbuf.o \
                $(BUILD)/user/cc/as/tc_tcfile.o
$(BUILD)/user/cc/as/%.o: user/cc/as/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/cc/as/tc_%.o: user/cc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/as: $(TC_AS_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TC_AS_OBJ) $(USER_LIB)
-include $(TC_AS_OBJ:.o=.d)
USER_PROGS  += cpp           # 11/22/26 (the C toolchain, track cpp): the C preprocessor, user/cc/cpp/
# 11/22/26 (the C toolchain, track cpp): cpp. The preprocessor is a library with one entry point, cpp_run() (user/cc/tc.h),
# and no system call in it (lex, cpp, direct, macro, expr); main.c is the program, with what every stage shares
# (user/cc/tcbuf.c, tcfile.c), built here into objects of its own.
TCCPP_LIB_SRC = $(addprefix user/cc/cpp/,lex.c cpp.c direct.c macro.c expr.c)
TCCPP_OBJ     = $(TCCPP_LIB_SRC:user/cc/cpp/%.c=$(BUILD)/user/tc-cpp/%.o) $(addprefix $(BUILD)/user/tc-cpp/,main.o tcbuf.o tcfile.o)
$(BUILD)/user/tc-cpp/%.o: user/cc/cpp/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/tc-cpp/%.o: user/cc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/cpp: $(TCCPP_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TCCPP_OBJ) $(USER_LIB)
-include $(TCCPP_OBJ:.o=.d)
USER_PROGS  += make          # 11/22/26 (the C toolchain, track make): make, a program of several files in user/make/
# make (11/22/26): everything in user/make/ but main.c makes no system call, and tests/host/test_make.c runs it against
# files, a clock and commands of its own. It uses the toolchain's buffer, messages and counted memory (user/cc/tcbuf.c,
# tcfile.c), built here into objects of make's own, so that this block needs no other track's rule.
MK_SRC        = $(wildcard user/make/*.c)
MK_OBJ        = $(MK_SRC:user/make/%.c=$(BUILD)/user/make/%.o) $(BUILD)/user/make/tc/tcbuf.o $(BUILD)/user/make/tc/tcfile.o
$(BUILD)/user/make/%.o: user/make/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/cc -c $< -o $@
$(BUILD)/user/make/tc/%.o: user/cc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/make: $(MK_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(MK_OBJ) $(USER_LIB)
-include $(MK_OBJ:.o=.d)
# 11/30/26 (the C toolchain, track rt, stage 2): the assembly files of three programs. What crash, fputest and
# wsettings do with instructions of their own (cli, hlt, in, int 0x40; the FPU's and SSE's registers; CPUID) was
# GCC's inline assembly in their C files, which SurfOS's own compiler does not take. Each has them as functions in
# an assembly file now, for either toolchain: crash and fputest are no longer one object each, so they get rules of
# their own here, and wsettings one more object.
$(BUILD)/user/obj/%.o: user/bin/%.S
	@mkdir -p $(dir $@)
	@echo "UAS  $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@
$(BUILD)/user/bin/crash $(BUILD)/user/bin/fputest: $(BUILD)/user/bin/%: $(BUILD)/user/obj/%.o $(BUILD)/user/obj/%asm.o \
                                                   $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(BUILD)/user/obj/$*asm.o $(USER_LIB)
WSETTINGS_OBJ += $(BUILD)/user/wsettings/cpu.o
$(BUILD)/user/bin/wsettings: $(BUILD)/user/wsettings/cpu.o
$(BUILD)/user/wsettings/cpu.o: user/wsettings/cpu.S
	@mkdir -p $(dir $@)
	@echo "UAS  $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@
-include $(BUILD)/user/obj/crashasm.d $(BUILD)/user/obj/fputestasm.d $(BUILD)/user/wsettings/cpu.d
# ---- TC=surf (11/30/26, the C toolchain, track rt, stage 2) -----------------------------------------------------
# make TC=surf: the user programs, libsurf.a, crt0.o and libcc.a are built by SurfOS's own toolchain as host tools
# ($(BUILD)/host/tc/cc, ld and ar) instead of GCC, GNU ld and GNU ar, into build/surf/ (the lines at the top of this
# file), and the initrd of that tree is build/surf/images/initrd.tar: make TC=surf test runs the smoke test against
# it. The kernel is not part of it: it is GCC's in either tree. Any other value of TC is refused, and without TC
# nothing here changes the build. It does not go together with TC_LD, which is the same switch for the linker alone.
#
# How: every rule for a file under $(BUILD)/user/ says $(CC), $(LD) and $(AR). For those files the three are
# tests/cc/surfcc.py in front of the toolchain's cc and ld (it turns a command line written for GCC into one for
# cc, drops by name the options that say what cc always does, and refuses any it does not know) and the
# toolchain's ar. cc writes no dependency files: surfcc.py writes each object's .d from what cc -E read, with the
# compiler in it, so the rules' own -include lines keep such a tree current. The programs and the libraries
# depend on ld, ar and libcc.a by the lines below (make 4.3 reads .EXTRA_PREREQS for a target by name only, not
# for a pattern). The tools are made before anything else is looked at (the included file below is their stamp).
#
# What GCC still builds in that tree is out by decision (the brief): TC_SURF_GCC_PROGS, six whole programs, GCC's
# and GNU ld's (Mbed TLS's, which are its library's code: undertow, fetch, wundertow, wchat, sha256sum; and the
# Spreadsheet, built for SSE2), there so that the initrd's own rule and the smoke test find them. They are linked
# against cc's libsurf, which the ABI allows and the corpus's mixing test holds to. Everything else under
# $(BUILD)/user/ is the toolchain's: libsurf.a, crt0.o, libcc.a and the other 98 programs, every object of them.
# These lines must stand below the last "USER_PROGS +=", as TC_LD's.
ifneq ($(TC),)
ifneq ($(TC),surf)
$(error TC=$(TC): only TC=surf (the user programs built by SurfOS's own toolchain, into build/surf/))
endif
endif
ifeq ($(TC),surf)
ifneq ($(TC_LD),)
$(error TC=surf and TC_LD=$(TC_LD) together: TC=surf links with SurfOS's ld already)
endif
# the three folders the Makefile names outright further down (the USB image's, its tests', the web tests'): override,
# so that the plain assignments there do not take them back to the normal tree's
override USB_DIR     = build/surf/usb
override USB_TESTDIR = build/surf/usb-test/O$(O)
override WEB_TESTDIR = build/surf/web-test/O$(O)
TC_SURF_TOOLS  = $(addprefix $(BUILD)/host/tc/,cc ld ar)
TC_SURF_LOG    = $(BUILD)/surf-log.jsonl
TC_SURF_GCC_PROGS   = undertow fetch wundertow wchat sha256sum wsheet
TC_SURF_GCC_DIRS    = $(addprefix $(BUILD)/user/,undertow/% fetch/% wundertow/% wchat/% wsheet/% mbedtls/%)
TC_SURF_GCC_FILES   = $(BUILD)/user/obj/sha256sum.o $(addprefix $(BUILD)/user/bin/,$(TC_SURF_GCC_PROGS))
$(BUILD)/user/%: CC = $(PYTHON) tests/cc/surfcc.py cc $(BUILD)/host/tc/cc --log $(TC_SURF_LOG) --
$(BUILD)/user/%: LD = $(PYTHON) tests/cc/surfcc.py ld $(BUILD)/host/tc/ld $(BUILD)/user/lib/libcc.a --log $(TC_SURF_LOG) --
$(BUILD)/user/%: AR = $(BUILD)/host/tc/ar
# every program is linked with libcc.a here (surfcc.py names it to ld), and no rule of a program's names it
$(addprefix $(BUILD)/user/bin/,$(filter-out $(TC_SURF_GCC_PROGS),$(USER_PROGS))): \
    .EXTRA_PREREQS = $(BUILD)/host/tc/ld tests/cc/surfcc.py $(BUILD)/user/lib/libcc.a
$(addprefix $(BUILD)/user/lib/,libsurf.a libcc.a libm.a): .EXTRA_PREREQS = $(BUILD)/host/tc/ar
$(TC_SURF_GCC_DIRS): CC = gcc
$(TC_SURF_GCC_DIRS): LD = ld
$(TC_SURF_GCC_DIRS): AR = ar
$(TC_SURF_GCC_FILES): CC = gcc
$(TC_SURF_GCC_FILES): LD = ld
TC_SURF_STAMP  = $(BUILD)/host/tc/surf-tools.mk
$(TC_SURF_STAMP): $(TC_SURF_TOOLS)
	@mkdir -p $(dir $@)
	@echo "# TC=surf: the toolchain's host tools were built (make reads this file to build them first)" > $@
-include $(TC_SURF_STAMP)
endif
# make test-surf: the smoke test against the initrd of a TC=surf tree, with the kernel at -O0 and at -O2 (the
# programs are the same at both: cc has one level). A target of its own, not a part of test-all: the integration
# gate runs it, under the suite lock as every smoke test.
.PHONY: test-surf
test-surf:
	$(MAKE) TC=surf O=0 test
	$(MAKE) TC=surf O=2 test
# ---- (the end of TC=surf's block) ------------------------------------------------------------------------------
# wkit, the window toolkit's demonstration (11/05/26): user/wkit/, its window logic host-tested on the fake desktop
# (tests/host/test_wkit.c)
WKIT_SRC      = $(wildcard user/wkit/*.c)
WKIT_OBJ      = $(WKIT_SRC:user/wkit/%.c=$(BUILD)/user/wkit/%.o)
$(BUILD)/user/wkit/%.o: user/wkit/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/wkit: $(WKIT_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WKIT_OBJ) $(USER_LIB)
-include $(WKIT_OBJ:.o=.d)
# 11/05/26 (the desktop applications, track kit): the window toolkit (gk.h, libsurf's user/libsurf/gk*.c, which the
# wildcard above builds in) on the host. Any program's window is host-tested so: compile with $(GK_HOST_FLAGS) and link
# $(GK_HOST_OBJ): libgui and the toolkit as they are, the desktop's drawing kit, and the fake desktop of
# tests/host/gk_fake.c (its rules are by unittest-kit's, below)
GK_HOST_FLAGS = $(HOSTFLAGS) -Itests/host/gk_shim -idirafter user/include
GK_HOST_OBJ   = $(patsubst user/libsurf/%.c,$(BUILD)/host/gk/%.o,user/libsurf/gui.c $(wildcard user/libsurf/gk*.c)) \
                $(BUILD)/host/gk/gk_fake.o $(HOSTLIB_OBJ) $(addprefix $(BUILD)/host/kernel/,user/libsurf/guikit.o \
                  shell/guidraw.o driver/fbcore.o driver/font8x16.o driver/cp437.o)
# surfsh, the SurfOS shell (10/6/26): a program of several files in user/surfsh/
SURFSH_SRC   = $(wildcard user/surfsh/*.c)
SURFSH_OBJ   = $(SURFSH_SRC:user/surfsh/%.c=$(BUILD)/user/surfsh/%.o)
# telnetd, the telnet server (10/6/26): user/telnetd/, its protocol module host-tested too
TELNETD_SRC  = $(wildcard user/telnetd/*.c)
TELNETD_OBJ  = $(TELNETD_SRC:user/telnetd/%.c=$(BUILD)/user/telnetd/%.o)
# Undertow, the web browser (10/10/26): user/undertow/, each module host-tested too (tests/host/test_undertow_*.c)
UNDERTOW_SRC = $(wildcard user/undertow/*.c)
UNDERTOW_OBJ = $(UNDERTOW_SRC:user/undertow/%.c=$(BUILD)/user/undertow/%.o)
# httpd, the web server (10/17/26): user/httpd/, its protocol module host-tested too (tests/host/test_httpd.c)
HTTPD_SRC    = $(wildcard user/httpd/*.c)
HTTPD_OBJ    = $(HTTPD_SRC:user/httpd/%.c=$(BUILD)/user/httpd/%.o)
# ftpd, the file transfer server (10/24/26): user/ftpd/, its protocol module host-tested too (tests/host/test_ftp.c)
FTPD_SRC     = $(wildcard user/ftpd/*.c)
FTPD_OBJ     = $(FTPD_SRC:user/ftpd/%.c=$(BUILD)/user/ftpd/%.o)
# fetch, the downloader (10/25/26): user/fetch/, its reading of responses host-tested too (tests/host/test_fetch.c),
# and of Undertow the URLs, the settings, the helpers and the transport with its TLS (linked below Mbed TLS's rules)
FETCH_SRC    = $(wildcard user/fetch/*.c)
FETCH_OBJ    = $(FETCH_SRC:user/fetch/%.c=$(BUILD)/user/fetch/%.o)
FETCH_UT_OBJ = $(addprefix $(BUILD)/user/undertow/,url.o config.o util.o transport.o tls_platform.o)
# wclock, the desktop's Clock as a program (10/26/26, stage C12): user/wclock/, its model host-tested too
# (tests/host/test_wclock.c)
WCLOCK_SRC   = $(wildcard user/wclock/*.c)
WCLOCK_OBJ   = $(WCLOCK_SRC:user/wclock/%.c=$(BUILD)/user/wclock/%.o)
# wcharmap, the desktop's Character Map as a program (10/26/26, stage C12): user/wcharmap/, its model host-tested
# with the console's code page 437 (tests/host/test_wcharmap.c)
WCHARMAP_SRC = $(wildcard user/wcharmap/*.c)
WCHARMAP_OBJ = $(WCHARMAP_SRC:user/wcharmap/%.c=$(BUILD)/user/wcharmap/%.o)
# wundertow, the web browser in a window (10/25/26, docs/superpowers/plans/2026-10-25-browser.md): user/wundertow/,
# each module host-tested (tests/host/test_wundertow_*.c); of Undertow the URLs, HTTP, the settings, the helpers, the
# transport with its TLS and the HTML scanner; the console's font (driver/font8x16.c), which it draws itself.
# 10/26/26: its window always (the windows for programs, M12), and the font from libsurf, which has it for libgui.
WUNDERTOW_SRC    = $(wildcard user/wundertow/*.c)
WUNDERTOW_OBJ    = $(WUNDERTOW_SRC:user/wundertow/%.c=$(BUILD)/user/wundertow/%.o)
WUNDERTOW_UT_OBJ = $(addprefix $(BUILD)/user/undertow/,url.o http.o config.o util.o transport.o tls_platform.o html_scan.o)
WUNDERTOW_CFLAGS = -Iuser/undertow -Iuser/wundertow


CC         = gcc
LD         = ld
AR         = ar
NASM       = nasm
NM         = nm
QEMU       = qemu-system-i386
PYTHON     = python3
GRUB_MKRESCUE = grub-mkrescue

QEMUMEM   ?= 64
QEMUFLAGS ?=
# the test disk on the primary IDE master and the initrd as a Multiboot module (see tools/mkimage.py)
QEMUDISK   = -drive file=$(DISKIMG),format=raw,if=ide,index=0,media=disk -initrd $(INITRD)

# V=1 shows the full commands
Q = $(if $(V),,@)

# Freestanding 32-bit code: no PIE, no stack protector, no CET, no SSE, no unwind tables.
# -fgnu89-inline keeps the 2004 "inline" definitions visible to other files (audit A7).
# 10/25/26 (L13): no x87 either. The FPU is the programs' (kernel/fpu.c switches their registers only when they
# use it), so the kernel never touches it: with -mno-80387 a float in kernel code becomes a call to libgcc, which
# the kernel does not link, and the link fails. USER_CFLAGS takes the flag out again.
CFLAGS     = -m32 -march=i486 -ffreestanding -fno-builtin -nostdlib -nostdinc \
             -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables \
             -fcf-protection=none -mno-sse -mno-sse2 -mno-mmx -mno-80387 \
             -fgnu89-inline -fno-strict-aliasing -fno-omit-frame-pointer \
             -Wall -Wno-main -g -O$(O) -Iinclude -MMD -MP
ASFLAGS    = -m32 -ffreestanding -nostdlib -fno-pie -g -Iinclude -MMD -MP
NASMFLAGS  = -felf32 -g -F dwarf
LDFLAGS    = -m elf_i386 -nostdlib -T linker.ld

# boot.o must come first so the Multiboot headers land inside the first 8 KB of the image.
SRC_S      = boot/boot.S
SRC_C      = $(wildcard kernel/*.c) $(wildcard mm/*.c) $(wildcard lib/blibc/*.c) \
             $(wildcard shell/*.c) $(wildcard fs/*.c) $(wildcard net/*.c) $(wildcard driver/*.c) $(wildcard driver/net/*.c) $(wildcard driver/dma/*.c) \
             $(wildcard driver/floppy/*.c) $(wildcard driver/net/3c905b/*.c) $(wildcard driver/usb/*.c) \
             $(wildcard driver/wifi/*.c) $(wildcard net/wlan/*.c) $(wildcard lib/crypto/*.c)
# kernel/setjmp.asm is a dead pre-Multiboot entry stub and is not built.
SRC_ASM    = kernel/traps.asm driver/dma/dma-asm.asm

OBJS       = $(SRC_S:%.S=$(BUILD)/%.o) $(SRC_C:%.c=$(BUILD)/%.o) $(SRC_ASM:%.asm=$(BUILD)/%.o)
DEPS       = $(OBJS:.o=.d) $(USER_LIB_OBJ:.o=.d) $(USER_PROGS:%=$(BUILD)/user/obj/%.d) $(SURFSH_OBJ:.o=.d) $(TELNETD_OBJ:.o=.d) \
             $(UNDERTOW_OBJ:.o=.d) $(HTTPD_OBJ:.o=.d) $(FTPD_OBJ:.o=.d) $(FETCH_OBJ:.o=.d) $(WCLOCK_OBJ:.o=.d) \
             $(WCHARMAP_OBJ:.o=.d) $(WUNDERTOW_OBJ:.o=.d)

all: $(KERNEL)

# The kernel is linked twice: pass 1 with an empty symbol table to learn the addresses,
# pass 2 with the real table (tools/gensyms.py) for backtraces. .ksyms sits after the
# code in linker.ld, so no text address changes between the passes.
STAGE1   = $(BUILD)/surfos.stage1
KSYMS0_C = $(BUILD)/ksyms0.c
KSYMS_C  = $(BUILD)/ksyms.c

$(KSYMS0_C): tools/gensyms.py
	@mkdir -p $(dir $@)
	$(Q)$(PYTHON) tools/gensyms.py < /dev/null > $@

$(STAGE1): $(OBJS) $(BUILD)/ksyms0.o linker.ld
	@echo "LD   $@ (pass 1)"
	$(Q)$(LD) $(LDFLAGS) -o $@ $(OBJS) $(BUILD)/ksyms0.o

$(KSYMS_C): $(STAGE1) tools/gensyms.py
	$(Q)$(NM) -n $(STAGE1) | $(PYTHON) tools/gensyms.py > $@

$(BUILD)/ksyms0.o: $(KSYMS0_C)
	$(Q)$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/ksyms.o: $(KSYMS_C)
	$(Q)$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJS) $(BUILD)/ksyms.o linker.ld
	@echo "LD   $@"
	$(Q)$(LD) $(LDFLAGS) -o $@ $(OBJS) $(BUILD)/ksyms.o
	$(Q)$(NM) -n $@ > $(BUILD)/surfos.sym
	@echo "built $@ ($$(stat -c %s $@) bytes, -O$(O))"

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC   $<"
	$(Q)$(CC) $(CFLAGS) -c $< -o $@

# 10/25/26 (track A, A3): the screen's drawing code at -O2 at every level, as Mbed TLS is (below): the laptop runs
# -O0 builds, and these loops draw every pixel of every glyph of the console and the desktop. The last -O wins.
$(BUILD)/driver/fbcore.o $(BUILD)/driver/framebuffer.o $(BUILD)/shell/guidraw.o $(BUILD)/shell/gui.o: CFLAGS += -O2

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	@echo "AS   $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/%.o: %.asm
	@mkdir -p $(dir $@)
	@echo "NASM $<"
	$(Q)$(NASM) $(NASMFLAGS) -MD $(@:.o=.d) $< -o $@

# -no-reboot makes a triple fault (or the shell's "reboot" command) end the emulator
# instead of looping through the boot log forever.
run: $(KERNEL) images
	$(QEMU) -m $(QEMUMEM) -kernel $(KERNEL) $(QEMUDISK) -nographic -no-reboot $(QEMUFLAGS)

run-vga: $(KERNEL) images
	$(QEMU) -m $(QEMUMEM) -kernel $(KERNEL) $(QEMUDISK) -serial stdio -no-reboot $(QEMUFLAGS)

# the smoke test also gets a blank 64 MB module, the scratch ramdisk rd1 that fdisk and mkfs may write
TESTMEM ?= 256
test: $(KERNEL) images
	$(PYTHON) tools/qemu-run.py --qemu $(QEMU) --kernel $(KERNEL) --mem $(TESTMEM) --disk $(DISKIMG) --initrd $(INITRD) --scratch 64 --test

test-all:
	$(MAKE) O=0 test
	$(MAKE) O=2 test

# 10/6/26: the guest's NIC on a raw link to tools/rawnet.py, which makes TCP segments by hand
test-tcp: $(KERNEL) images
	$(PYTHON) tools/qemu-tcp.py --qemu $(QEMU) --kernel $(KERNEL) --initrd $(INITRD) --test

debug: $(KERNEL) images
	@echo "in another terminal: gdb $(KERNEL) -ex 'target remote :1234'"
	$(QEMU) -m $(QEMUMEM) -kernel $(KERNEL) $(QEMUDISK) -nographic -no-reboot -s -S $(QEMUFLAGS)

iso: $(ISO)

$(ISO): $(KERNEL) boot/grub.cfg $(INITRD)
	rm -rf $(BUILD)/iso
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(KERNEL) $(BUILD)/iso/boot/surfos.bin
	cp $(INITRD) $(BUILD)/iso/boot/initrd.tar
	cp boot/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	$(GRUB_MKRESCUE) -o $@ $(BUILD)/iso 2>&1 | grep -v "^xorriso" || true
	@test -s $@ && echo "built $@" || { echo "grub-mkrescue failed (is grub-pc-bin installed?)"; rm -f $@; exit 1; }

run-iso: $(ISO) $(DISKIMG)
	$(QEMU) -m $(QEMUMEM) -cdrom $(ISO) -boot d -drive file=$(DISKIMG),format=raw,if=ide,index=0,media=disk -nographic -no-reboot $(QEMUFLAGS)

# ---- images -------------------------------------------------------------------------------
images: $(DISKIMG) $(INITRD) $(FOREIGNIMG)

# a FAT32 stick as another computer leaves it (mkfs.fat + mtools), for the USB storage tests
$(FOREIGNIMG): tools/mkimage.py | $(IMAGES)
	@echo "IMG  $@"
	$(Q)$(PYTHON) tools/mkimage.py foreign $@

$(IMAGES):
	$(Q)mkdir -p $@

# 10/9/26 (the development loop): the initrd's etc/build-id names the build, the source revision (-dirty with
# uncommitted changes: SURFOS_REV and SURFOS_DIRTY, below) and the UTC time it was made; tools/devloop.py checks it
# after a reboot. Both initrds are made again at every build (FORCE), so the time is always that build's.
BUILD_REV  = $(SURFOS_REV)$(if $(filter yes,$(SURFOS_DIRTY)),-dirty)
FORCE:

# 10/10/26 (Wi-Fi): Intel's firmware for the laptop's card, with its licence, under /lib/firmware/ of the USB
# image's initrd when tools/fetch-firmware.py has put it in firmware/ (never committed); without it the initrd is
# as before. The QEMU initrd (build/images/) has no Intel card to load it into and stays as it was.
define initrd_firmware
if ls firmware/*.ucode > /dev/null 2>&1; then mkdir -p $(1)/lib/firmware && cp firmware/*.ucode firmware/LICENCE.* $(1)/lib/firmware/; fi
endef

# 10/11/26 (Undertow): the licence of Mbed TLS, whose code /bin/undertow carries (10/25/26: and /bin/fetch), in
# /licenses/ of both initrds
# (Apache-2.0 asks for it with every copy of the program). The fetch put it in third_party/ before undertow was built.
define initrd_licenses
mkdir -p $(1)/licenses && cp third_party/mbedtls/LICENSE $(1)/licenses/mbedtls.txt
endef

$(INITRD): $(ROOTFS_FILES) $(USER_BINS) $(SYSROOT_FILES) tools/mkimage.py FORCE | $(IMAGES)
	@echo "IMG  $@"
	$(Q)rm -rf $(IMAGES)/initrd && mkdir -p $(IMAGES)/initrd/bin && cp -r rootfs/. $(IMAGES)/initrd/ && cp $(USER_BINS) $(IMAGES)/initrd/bin/
	$(Q)$(call initrd_licenses,$(IMAGES)/initrd)
	$(Q)$(call initrd_sysroot,$(IMAGES)/initrd)
	$(Q)$(PYTHON) tools/mkimage.py initrd $@ $(IMAGES)/initrd --build-id $(BUILD_REV)

# ---- user programs --------------------------------------------------------------------
user: $(USER_BINS)

$(BUILD)/user/lib/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_LIB_CFLAGS) -c $< -o $@

$(USER_LIB): $(USER_LIB_OBJ)
	@echo "AR   $@"
	$(Q)rm -f $@ && $(AR) rcs $@ $(USER_LIB_OBJ)

$(USER_CRT0): user/libsurf/crt0.S
	@mkdir -p $(dir $@)
	@echo "UAS  $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/user/obj/%.o: user/bin/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/%: $(BUILD)/user/obj/%.o $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(USER_LIB)

# keep the program objects (make would delete them as intermediates and rebuild them every time)
.SECONDARY: $(USER_PROGS:%=$(BUILD)/user/obj/%.o)

# surfsh is linked from its own objects: an explicit rule, which make prefers to the one-file pattern above
$(BUILD)/user/surfsh/%.o: user/surfsh/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/surfsh: $(SURFSH_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(SURFSH_OBJ) $(USER_LIB)

# wclock likewise (10/26/26)
$(BUILD)/user/wclock/%.o: user/wclock/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/wclock: $(WCLOCK_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WCLOCK_OBJ) $(USER_LIB)

# wcharmap likewise (10/26/26)
$(BUILD)/user/wcharmap/%.o: user/wcharmap/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/wcharmap: $(WCHARMAP_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WCHARMAP_OBJ) $(USER_LIB)

# wview likewise (11/05/26, the desktop applications, track img)
$(BUILD)/user/wview/%.o: user/wview/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/wview: $(WVIEW_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WVIEW_OBJ) $(USER_LIB)
-include $(wildcard $(BUILD)/user/wview/*.d)

# telnetd likewise
$(BUILD)/user/telnetd/%.o: user/telnetd/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/telnetd: $(TELNETD_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TELNETD_OBJ) $(USER_LIB)

# Undertow likewise (10/11/26)
$(BUILD)/user/undertow/%.o: user/undertow/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/undertow: $(UNDERTOW_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(UNDERTOW_OBJ) $(USER_LIB)

# httpd likewise (10/17/26)
$(BUILD)/user/httpd/%.o: user/httpd/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/httpd: $(HTTPD_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(HTTPD_OBJ) $(USER_LIB)

# ftpd likewise (10/24/26)
$(BUILD)/user/ftpd/%.o: user/ftpd/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/ftpd: $(FTPD_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(FTPD_OBJ) $(USER_LIB)

# fetch likewise (10/25/26), with Undertow's headers; its link rule is below Mbed TLS's
$(BUILD)/user/fetch/%.o: user/fetch/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -Iuser/undertow -c $< -o $@

$(DISKIMG): $(DISK_FILES) tools/mkimage.py | $(IMAGES)
	@echo "IMG  $@"
	$(Q)$(PYTHON) tools/mkimage.py disk $@ 16 $(DISK_FILES)

# ---- USB boot image for UEFI PCs (docs/USB-BOOT.md) ---------------------------------------
# The image carries this level's kernel and an initrd of this level's user programs; the shared
# build/images/initrd.tar is whichever level was built last, so it is not used here.
USB_DIR      = build/usb
USB_IMAGE    = $(USB_DIR)/surfos-ideapad-15iil05.img
USB_INITRD   = $(BUILD)/initrd.tar
# 10/17/26 (one stick): the image's files as a folder, to copy onto a FAT32 stick instead (tools/stick.py)
USB_STICK    = $(USB_DIR)/stick
USB_TESTDIR  = build/usb-test/O$(O)
GRUB_FILE    = grub-file
QEMU64       = qemu-system-x86_64
# devenv/build.sh passes these in: the Docker copy of the tree has no .git
SURFOS_REV   ?= $(shell git rev-parse --short=12 HEAD 2>/dev/null || echo unknown)
SURFOS_DIRTY ?= $(shell git rev-parse --git-dir >/dev/null 2>&1 && { test -z "$$(git status --porcelain 2>/dev/null)" && echo no || echo yes; } || echo unknown)
OVMF_ARGS    = $(if $(OVMF_CODE),--ovmf-code $(OVMF_CODE)) $(if $(OVMF_VARS),--ovmf-vars $(OVMF_VARS))

$(USB_INITRD): $(ROOTFS_FILES) $(USER_BINS) $(SYSROOT_FILES) tools/mkimage.py FORCE
	@echo "IMG  $@"
	$(Q)rm -rf $(BUILD)/initrd && mkdir -p $(BUILD)/initrd/bin && cp -r rootfs/. $(BUILD)/initrd/ && cp $(USER_BINS) $(BUILD)/initrd/bin/
	$(Q)$(call initrd_firmware,$(BUILD)/initrd)
	$(Q)$(call initrd_licenses,$(BUILD)/initrd)
	$(Q)$(call initrd_sysroot,$(BUILD)/initrd)
	$(Q)$(PYTHON) tools/mkimage.py initrd $@ $(BUILD)/initrd --build-id $(BUILD_REV)

usb-image: $(KERNEL) $(USB_INITRD) boot/grub-usb.cfg boot/grub-usb-bootstrap.cfg tools/mkusb.py
	@mkdir -p $(USB_DIR)
	$(Q)$(GRUB_FILE) --is-x86-multiboot $(KERNEL) && $(GRUB_FILE) --is-x86-multiboot2 $(KERNEL) \
		|| { echo "$(KERNEL): grub-file does not find both Multiboot headers"; exit 1; }
	$(PYTHON) tools/mkusb.py --kernel $(KERNEL) --initrd $(USB_INITRD) --output $(USB_IMAGE) \
		--optimization O$(O) --source-rev $(SURFOS_REV) --source-dirty $(SURFOS_DIRTY) --stick-dir $(USB_STICK)

# boots the image file itself (no -kernel): OVMF with fresh variables, xHCI + usb-storage
test-usb: usb-image
	$(PYTHON) tools/qemu-usb.py --qemu $(QEMU64) --image $(USB_IMAGE) --output-dir $(USB_TESTDIR) $(OVMF_ARGS) --test

test-mkusb:
	$(PYTHON) -m unittest discover -s tests -p test_mkusb.py -v

# 10/9/26 (the development loop): tools/devloop.py's own logic, the data stick image (tools/mkimage.py) and the build
# id; nothing connects anywhere (tools/qemu-usb.py's devloop scenario drives devloop.py against QEMU)
test-devloop:
	$(PYTHON) -m unittest discover -s tests -p test_devloop.py -v
.PHONY: test-devloop

# host-side unit tests for the pure parts of blibc (formatter, strings), see tests/host/
HOSTCC    ?= gcc
# -m32 when the host can link 32-bit programs (libc6-dev-i386), so long is 32 bits like in the kernel
HOST32    := $(shell echo 'int main(void){return 0;}' | $(HOSTCC) -m32 -x c - -o /dev/null 2>/dev/null && echo -m32)
HOSTFLAGS ?= $(HOST32) -O1 -g -Wall
HOSTLIB_SRC = lib/blibc/vsnprintf.c lib/blibc/string.c lib/blibc/memory.c lib/blibc/stdlib.c lib/blibc/ctype.c
HOSTLIB_OBJ = $(HOSTLIB_SRC:lib/blibc/%.c=$(BUILD)/host/%.o)

$(BUILD)/host/%.o: lib/blibc/%.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -ffreestanding -fno-builtin -nostdinc -Iinclude -include tests/host/surf_names.h -c $< -o $@

$(BUILD)/host/test_blibc: tests/host/test_blibc.c $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $^ -o $@

# kernel code with no hardware access, tested the same way: the Multiboot 2 parser, the free-frame
# arithmetic, the framebuffer renderer and the USB descriptor/NCM parser. The tests see SurfOS
# headers, as the kernel does.
HOSTKERN_FLAGS = -ffreestanding -fno-builtin -nostdinc -Iinclude -include tests/host/surf_names.h -MMD -MP
$(BUILD)/host/kernel/%.o: %.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -c $< -o $@

$(BUILD)/host/test_bootinfo: tests/host/test_bootinfo.c $(BUILD)/host/kernel/kernel/multiboot2.o $(BUILD)/host/kernel/mm/memrange.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

$(BUILD)/host/test_framebuffer: tests/host/test_framebuffer.c $(BUILD)/host/kernel/driver/fbcore.o $(BUILD)/host/kernel/driver/font8x16.o \
                                $(BUILD)/host/kernel/driver/fbfont.o $(BUILD)/host/kernel/driver/font12x24.o \
                                $(BUILD)/host/kernel/driver/font16x32.o $(BUILD)/host/kernel/kernel/multiboot2.o \
                                $(BUILD)/host/kernel/mm/memrange.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

$(BUILD)/host/test_usb: tests/host/test_usb.c $(BUILD)/host/kernel/driver/usb/usbdesc.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

$(BUILD)/host/test_part: tests/host/test_part.c $(BUILD)/host/kernel/driver/parttab.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# 10/10/26: Intel's Wi-Fi firmware files (driver/wifi/iwl_fw.c), against the real ones in firmware/ when fetched
$(BUILD)/host/test_iwlfw: tests/host/test_iwlfw.c $(BUILD)/host/kernel/driver/wifi/iwl_fw.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# 10/7/26: lspci -v's and wifiinfo's reading of PCI configuration space
$(BUILD)/host/test_pciinfo: tests/host/test_pciinfo.c $(BUILD)/host/kernel/driver/pciinfo.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# the SurfOS prompt (10/6/26), the same file in the kernel's shell and in libsurf for surfsh
$(BUILD)/host/test_prompt: tests/host/test_prompt.c $(BUILD)/host/kernel/shell/prompt.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# 10/18/26 (audit B60): cp (shell/cp.c, both kernels' shells) against a file layer the test scripts; its printf() and
# strerror() renamed so that the test keeps the host's
$(BUILD)/host/kernel/shell/cp_test.o: shell/cp.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (cp test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -Dprintf=cp_printf -Dstrerror=cp_strerror -c $< -o $@

$(BUILD)/host/test_cp: tests/host/test_cp.c $(BUILD)/host/kernel/shell/cp_test.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# the console's character set (10/6/26): code page 437, the UTF-8 decoder, the font in the same order
$(BUILD)/host/test_cp437: tests/host/test_cp437.c $(BUILD)/host/kernel/driver/cp437.o $(BUILD)/host/kernel/driver/font8x16.o \
                          $(BUILD)/host/kernel/driver/font12x24.o $(BUILD)/host/kernel/driver/font16x32.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# the console and its pager (10/6/26): the real console.c, tty.c and cp437.c on the host, with pager_bridge.c for
# the rest of the kernel and pager_shim/ for port I/O and the interrupt flag; the test runs every task as a thread
PAGER_FLAGS = -DSIM_PREEMPT -Itests/host/pager_shim $(HOSTKERN_FLAGS) -fgnu89-inline
PAGER_OBJ   = $(BUILD)/host/pager/kernel/console.o $(BUILD)/host/pager/kernel/tty.o $(BUILD)/host/pager/driver/cp437.o \
              $(BUILD)/host/pager/tests/host/pager_bridge.o
$(BUILD)/host/pager/%.o: %.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (pager test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(PAGER_FLAGS) -c $< -o $@

$(BUILD)/host/test_pager: tests/host/test_pager.c tests/host/vt_cases.h $(PAGER_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -pthread $(filter %.c %.o,$^) -o $@

# 10/16/26 (audit B5-B11): the block cache and FAT together, fs/bcache.c, fs/fat.c and fs/fat_mkfs.c as they are, over
# RAM disks that refuse writes on request, with a check of the image after every write the disk stores
# (tests/host/test_fatfs.c); tests/host/pager_shim stands in for the interrupt flag
FATFS_FLAGS = -Itests/host/pager_shim $(HOSTKERN_FLAGS) -fgnu89-inline
FATFS_OBJ   = $(BUILD)/host/fatfs/fs/bcache.o $(BUILD)/host/fatfs/fs/fat.o $(BUILD)/host/fatfs/fs/fat_mkfs.o
$(BUILD)/host/fatfs/%.o: %.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fatfs test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) -c $< -o $@

$(BUILD)/host/test_fatfs: tests/host/test_fatfs.c $(FATFS_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) $^ -o $@

# 10/24/26 (storage, milestone 1 on x86): the same harness with x86's scenarios: a save pulled at every write it makes,
# twins, a rename over a file in place, unmounts beside writes (tests/host/test_fatsave.c; test_fatfs.c until the two
# lines were joined, 10/31/26)
$(BUILD)/host/test_fatsave: tests/host/test_fatsave.c $(FATFS_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) $^ -o $@

# 10/16/26 (round fs-fix-2, audit B12-B19): the randomized harness of the review of B5-B11, kept as a test: random
# FAT operations over a disk that refuses writes, and reads, at random, with test_fatfs.c's oracle and checks of the
# image (tests/host/test_fatfuzz.c: a fixed set of seeds, about 10 s in the devenv)
$(BUILD)/host/test_fatfuzz: tests/host/test_fatfuzz.c tests/host/test_fatfs.c $(FATFS_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) tests/host/test_fatfuzz.c $(FATFS_OBJ) $(HOSTLIB_OBJ) -o $@

# and its threaded one: the cache and FAT run by host threads at once with the kernel's waits made real
# (tests/host/test_fatconc.c; its host side fatconc_host.c is built with the host's headers, fatconc_shim/ stands in
# for the interrupt lock): four settings, 3 s each (10/16/26, round fs-fix-3: the fourth is the review of B12-B19's,
# six writers on a small volume, which found trim_chain()'s window, B25); 10/17/26 (round fs-fix-7, audit B46): and
# `umount`, an umount interrupted while another thread's write is in flight (about 1 s)
FATCONC_FLAGS = -Itests/host/fatconc_shim $(HOSTKERN_FLAGS) -fgnu89-inline
# 10/16/26 (round fs-fix-3): in the cache and FAT, curTask stands for the calling thread's own task (fatconc_task(),
# tests/host/test_fatconc.c): a block one thread's operation sets aside is the other threads' syncs' debt (audit B26)
FATCONC_FSFLAGS = $(FATCONC_FLAGS) '-DcurTask=(*fatconc_task())'
FATCONC_OBJ   = $(BUILD)/host/fatconc/fs/bcache.o $(BUILD)/host/fatconc/fs/fat.o $(BUILD)/host/fatconc/fs/fat_mkfs.o
$(BUILD)/host/fatconc/fs/%.o: fs/%.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fatconc test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATCONC_FSFLAGS) -c $< -o $@
$(BUILD)/host/fatconc/fatconc_host.o: tests/host/fatconc_host.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fatconc test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -c $< -o $@
$(BUILD)/host/test_fatconc: tests/host/test_fatconc.c $(FATCONC_OBJ) $(BUILD)/host/fatconc/fatconc_host.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATCONC_FLAGS) -pthread $^ -o $@

# mkfs writes image files (a temporary directory, sparse, removed afterwards); fsck.fat and mtools check them.
# fs/vfs.h reaches console.h's 2004 inline declarations, so these two use the kernel's inline rules.
$(BUILD)/host/test_mkfs $(BUILD)/host/kernel/fs/fat_mkfs.o: HOSTKERN_FLAGS += -fgnu89-inline
$(BUILD)/host/test_mkfs: tests/host/test_mkfs.c $(BUILD)/host/kernel/fs/fat_mkfs.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

# 10/25/26 (robustness, B1): the kernel heap, mm/kalloc.c as it is, in a static array of the test whose frame
# allocator refuses on demand (tests/host/kalloc_host.h, test_kalloc.c), and the rule of the frame classes (mm/pmm.h)
KALLOC_FLAGS = -Itests/host/pager_shim $(HOSTKERN_FLAGS) -fgnu89-inline
$(BUILD)/host/kalloc/mm/kalloc.o: mm/kalloc.c tests/host/kalloc_host.h tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (kalloc test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(KALLOC_FLAGS) -include tests/host/kalloc_host.h -c $< -o $@

$(BUILD)/host/test_kalloc: tests/host/test_kalloc.c tests/host/kalloc_host.h $(BUILD)/host/kalloc/mm/kalloc.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(KALLOC_FLAGS) $(filter %.c %.o,$^) -o $@

test-kalloc: $(BUILD)/host/test_kalloc
	$(BUILD)/host/test_kalloc
unittest: test-kalloc
.PHONY: test-kalloc

# the user C library (10/5/26): its portable parts against the host libc, every symbol renamed
HOSTUSER_SRC = user/libsurf/printf.c user/libsurf/string.c user/libsurf/stdlib.c user/libsurf/ctype.c \
               user/libsurf/time.c user/libsurf/malloc.c
HOSTUSER_SRC += user/libsurf/strtod.c           # 11/01/26: sscanf's floating point
HOSTUSER_OBJ = $(HOSTUSER_SRC:user/libsurf/%.c=$(BUILD)/host/libsurf/%.o)
$(BUILD)/host/libsurf/%.o: user/libsurf/%.c tests/host/libsurf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -ffreestanding -fno-builtin -nostdinc -Iuser/include -include tests/host/libsurf_names.h -MMD -MP -c $< -o $@

$(BUILD)/host/test_libc: tests/host/test_libc.c $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $^ -o $@

# 10/17/26: edit's saving and rx's start, user/bin/edit.c and rx.c as they are, against the user headers with
# the C library's and the system calls' names, on the in-memory file system of tests/host/sim_fs.c
SIM_FLAGS = -ffreestanding -fno-builtin -nostdinc -Iuser/include -include tests/host/libsurf_names.h \
            -include tests/host/sim_names.h -MMD -MP
$(BUILD)/host/sim/%.o: tests/host/%.c tests/host/sim_fs.h tests/host/sim_names.h tests/host/libsurf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(SIM_FLAGS) -c $< -o $@
$(BUILD)/host/sim/edit_bridge.o: user/bin/edit.c tests/host/edit_sim.h
$(BUILD)/host/sim/rx_bridge.o: user/bin/rx.c
$(BUILD)/host/test_edit: tests/host/test_edit.c tests/host/edit_sim.h $(BUILD)/host/sim/edit_bridge.o $(BUILD)/host/sim/sim_fs.o \
                         $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_edit.c $(filter %.o,$^) -o $@
$(BUILD)/host/test_rx: tests/host/test_rx.c tests/host/sim_fs.h $(BUILD)/host/sim/rx_bridge.o $(BUILD)/host/sim/sim_fs.o $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_rx.c $(filter %.o,$^) -o $@
test-edit: $(BUILD)/host/test_edit $(BUILD)/host/test_rx
	$(BUILD)/host/test_edit
	$(BUILD)/host/test_rx
unittest: test-edit
.PHONY: test-edit

# 10/24/26: surfsh's parser, unparser and expansions, user/surfsh/*.c as they are, against the user headers with the
# C library's names (tests/host/surfsh_bridge.c gives them what they need of the rest of surfsh, tests/host/sim_fs.c the
# system calls)
SURFSH_HOST_OBJ = $(addprefix $(BUILD)/host/surfsh/,parse.o unparse.o expand.o util.o vars.o arith.o glob.o test.o printf.o)
$(BUILD)/host/surfsh/%.o: user/surfsh/%.c user/surfsh/surfsh.h tests/host/libsurf_names.h tests/host/sim_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(SIM_FLAGS) -c $< -o $@
$(BUILD)/host/sim/surfsh_bridge.o: tests/host/surfsh_sim.h user/surfsh/surfsh.h
$(BUILD)/host/test_surfsh: tests/host/test_surfsh.c tests/host/surfsh_sim.h $(BUILD)/host/sim/surfsh_bridge.o $(SURFSH_HOST_OBJ) \
                           $(BUILD)/host/sim/sim_fs.o $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_surfsh.c $(filter %.o,$^) -o $@
test-surfsh: $(BUILD)/host/test_surfsh
	$(BUILD)/host/test_surfsh
unittest: test-surfsh
.PHONY: test-surfsh

# 10/25/26 (track A, A5): surfsh's line editor and Tab, user/surfsh/editor.c and complete.c as they are (with parse.c
# and util.c), keys given a read at a time on a terminal whose screen is read back (tests/host/editor_bridge.c)
EDITOR_HOST_OBJ = $(addprefix $(BUILD)/host/surfsh/,editor.o complete.o parse.o util.o)
$(BUILD)/host/sim/editor_bridge.o: tests/host/editor_sim.h user/surfsh/surfsh.h
$(BUILD)/host/test_editor: tests/host/test_editor.c tests/host/editor_sim.h $(BUILD)/host/sim/editor_bridge.o \
                           $(EDITOR_HOST_OBJ) $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_editor.c $(filter %.o,$^) -o $@
test-editor: $(BUILD)/host/test_editor
	$(BUILD)/host/test_editor
unittest: test-editor
.PHONY: test-editor

# telnetd's telnet protocol (10/6/26): user/telnetd/telnet.c makes no calls, so it builds as it is
$(BUILD)/host/test_telnet: tests/host/test_telnet.c user/telnetd/telnet.c user/telnetd/telnet.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/telnetd tests/host/test_telnet.c user/telnetd/telnet.c -o $@

# 10/6/26: telnetd's server loop, user/telnetd/server.c as it is, against a simulated kernel (tests/host/telnetd/surf.h)
$(BUILD)/host/test_telnetd: tests/host/test_telnetd.c tests/host/telnetd/surf.h user/telnetd/server.c user/telnetd/telnetd.h \
                            user/telnetd/telnet.c user/telnetd/telnet.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/telnetd -Iuser/telnetd tests/host/test_telnetd.c user/telnetd/telnet.c -o $@

# 10/17/26: httpd's HTTP protocol, user/httpd/http.c as it is (it makes no system calls)
$(BUILD)/host/test_httpd: tests/host/test_httpd.c user/httpd/http.c user/httpd/http.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/httpd tests/host/test_httpd.c user/httpd/http.c -o $@

# 10/24/26: ftpd's FTP protocol, user/ftpd/ftp.c as it is (it makes no system calls)
$(BUILD)/host/test_ftp: tests/host/test_ftp.c user/ftpd/ftp.c user/ftpd/ftp.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/ftpd tests/host/test_ftp.c user/ftpd/ftp.c -o $@

# 10/25/26: what fetch reads of an HTTP response, user/fetch/fetchhttp.c as it is (it makes no system calls)
$(BUILD)/host/test_fetch: tests/host/test_fetch.c user/fetch/fetchhttp.c user/fetch/fetch.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/fetch tests/host/test_fetch.c user/fetch/fetchhttp.c -o $@

# 10/26/26 (stage C12): the Clock's model, user/wclock/clock.c as it is (it makes no system calls)
$(BUILD)/host/test_wclock: tests/host/test_wclock.c user/wclock/clock.c user/wclock/clock.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wclock tests/host/test_wclock.c user/wclock/clock.c -o $@

# 10/26/26 (stage C12): the Character Map's model, user/wcharmap/charmap.c as it is, with the console's real code
# page 437 (driver/cp437.c, which libsurf builds); it finds surfos/cp437.h in user/include after the host's headers
$(BUILD)/host/test_wcharmap: tests/host/test_wcharmap.c user/wcharmap/charmap.c user/wcharmap/charmap.h \
                             user/include/surfos/cp437.h $(BUILD)/host/kernel/driver/cp437.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wcharmap -idirafter user/include tests/host/test_wcharmap.c user/wcharmap/charmap.c \
	    $(BUILD)/host/kernel/driver/cp437.o -o $@

# 11/01/26 (the command-line suite, track archive): gzip, gunzip and zcat are one tool with three mains (user/gzip/), tar
# reads and writes gzip itself, and unzip shares tar's rules for names (user/tar/arpath.c)
GZTOOL_OBJ = $(addprefix $(BUILD)/user/gzip/,tool.o gzfile.o)
TAR_OBJ    = $(addprefix $(BUILD)/user/tar/,tar.o tarfile.o arpath.o) $(BUILD)/user/gzip/gzfile.o
UNZIP_OBJ  = $(addprefix $(BUILD)/user/unzip/,unzip.o zipfile.o) $(BUILD)/user/tar/arpath.o
$(BUILD)/user/gzip/%.o: user/gzip/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/tar/%.o: user/tar/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/unzip/%.o: user/unzip/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(addprefix $(BUILD)/user/bin/,gzip gunzip zcat): $(BUILD)/user/bin/%: $(BUILD)/user/gzip/%.o $(GZTOOL_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(GZTOOL_OBJ) $(USER_LIB)
$(BUILD)/user/bin/tar: $(TAR_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TAR_OBJ) $(USER_LIB)
$(BUILD)/user/bin/unzip: $(UNZIP_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(UNZIP_OBJ) $(USER_LIB)
-include $(wildcard $(BUILD)/user/gzip/*.d $(BUILD)/user/tar/*.d $(BUILD)/user/unzip/*.d)

# Their host tests: libsurf's CRC-32, inflate and deflate alone (test_deflate), then each tool as it is on the simulated
# FAT of tests/host/ar_sim.c, against SurfOS's headers with libsurf's names, as test_edit does. Plain flags only: the
# sanitizer runs are tests/archive-sanitize.sh's, natively on the Mac. A -fsanitize build must never enter `make unittest`:
# one hung at 99% CPU in the Docker image, under qemu-i386, and compiling is no test of that.
AR_SIM_FLAGS = $(HOSTFLAGS) -Wno-main -ffreestanding -fno-builtin -nostdinc -Iuser/include -include tests/host/libsurf_names.h \
               -include tests/host/ar_names.h -MMD -MP
AR_HOST_FLAGS = $(HOSTFLAGS) -Wno-unused-function -Itests/host
AR_TEST_OBJ = $(addprefix $(BUILD)/host/archive/,ar_sim.o ar_crc.o libsurf/crc32.o libsurf/inflate.o libsurf/deflate.o) \
              $(filter-out %/malloc.o,$(HOSTUSER_OBJ))
$(BUILD)/host/archive/%.o: user/%.c tests/host/libsurf_names.h tests/host/ar_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(AR_SIM_FLAGS) -c $< -o $@
$(BUILD)/host/archive/tar/tar.o: AR_SIM_FLAGS += -Dmain=tar_main
$(BUILD)/host/archive/unzip/unzip.o: AR_SIM_FLAGS += -Dmain=unzip_main
$(BUILD)/host/archive/%.o: tests/host/%.c tests/host/ar_sim.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host -c $< -o $@
$(BUILD)/host/test_deflate: tests/host/test_deflate.c user/libsurf/crc32.c user/libsurf/inflate.c user/libsurf/deflate.c \
                            user/include/crc32.h user/include/inflate.h user/include/deflate.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -idirafter user/include $(filter %.c,$^) -o $@
$(BUILD)/host/test_gztool: tests/host/test_gztool.c tests/host/ar_host.h tests/host/ar_sim.h \
                           $(addprefix $(BUILD)/host/archive/gzip/,tool.o gzfile.o) $(AR_TEST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(AR_HOST_FLAGS) $(filter %.c %.o,$^) -o $@
$(BUILD)/host/test_tar: tests/host/test_tar.c tests/host/ar_host.h tests/host/ar_sim.h \
                        $(addprefix $(BUILD)/host/archive/,tar/tar.o tar/tarfile.o tar/arpath.o gzip/gzfile.o) $(AR_TEST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(AR_HOST_FLAGS) $(filter %.c %.o,$^) -o $@
$(BUILD)/host/test_unzip: tests/host/test_unzip.c tests/host/ar_host.h tests/host/ar_sim.h \
                          $(addprefix $(BUILD)/host/archive/,unzip/unzip.o unzip/zipfile.o tar/arpath.o) \
                          $(BUILD)/host/kernel/driver/cp437.o $(AR_TEST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(AR_HOST_FLAGS) $(filter %.c %.o,$^) -o $@
-include $(wildcard $(BUILD)/host/archive/*/*.d)
unittest: unittest-archive
.PHONY: unittest-archive
unittest-archive: $(BUILD)/host/test_deflate $(BUILD)/host/test_gztool $(BUILD)/host/test_tar $(BUILD)/host/test_unzip
	$(BUILD)/host/test_deflate
	$(BUILD)/host/test_gztool
	$(BUILD)/host/test_tar
	$(BUILD)/host/test_unzip

# 11/01/26 (the command-line suite, track sys): what top, watch and man know, user/bin/termview.h, topmodel.h, watchtext.h and
# manutil.h as they are; then every name's page. Never a -fsanitize build here: one compiles in the Docker image and then
# hangs under its qemu-i386, so these tests run under clang's sanitizers natively on the Mac, by hand
# (docs/superpowers/plans/2026-11-01-cli-suite-sys.md)
SYS_HOSTFLAGS = $(HOSTFLAGS) -Iuser/bin -idirafter user/include
$(BUILD)/host/test_top: tests/host/test_top.c user/bin/topmodel.h user/bin/termview.h include/surfos/proc.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(SYS_HOSTFLAGS) tests/host/test_top.c -o $@
$(BUILD)/host/test_watch: tests/host/test_watch.c user/bin/watchtext.h user/bin/termview.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(SYS_HOSTFLAGS) tests/host/test_watch.c -o $@
$(BUILD)/host/test_manutil: tests/host/test_manutil.c user/bin/manutil.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(SYS_HOSTFLAGS) tests/host/test_manutil.c -o $@
unittest: unittest-sys
.PHONY: unittest-sys
unittest-sys: $(BUILD)/host/test_top $(BUILD)/host/test_watch $(BUILD)/host/test_manutil
	$(BUILD)/host/test_top
	$(BUILD)/host/test_watch
	$(BUILD)/host/test_manutil
	$(PYTHON) -m unittest discover -s tests -p test_man.py

# 11/01/26 (the command-line suite, track lang): bc, a program of several files in user/bc/. tests/host/test_bc.c runs
# num.c, parse.c, vm.c and lib.c as they are, their memory through tests/host/bc_alloc.h; only main.c makes system calls.
# No sanitizer build here: the test's header says how to run them on the Mac.
BC_SRC       = $(wildcard user/bc/*.c)
BC_OBJ       = $(BC_SRC:user/bc/%.c=$(BUILD)/user/bc/%.o)
BC_HOST_OBJ  = $(addprefix $(BUILD)/host/bc/,num.o parse.o vm.o lib.o)
DEPS        += $(BC_OBJ:.o=.d)
$(BUILD)/user/bc/%.o: user/bc/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/bc: $(BC_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(BC_OBJ) $(USER_LIB)

$(BUILD)/host/bc/%.o: user/bc/%.c user/bc/bc.h user/bc/num.h tests/host/bc_alloc.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -include tests/host/bc_alloc.h -c $< -o $@

$(BUILD)/host/test_bc: tests/host/test_bc.c $(BC_HOST_OBJ)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/bc tests/host/test_bc.c $(BC_HOST_OBJ) -o $@

unittest: unittest-lang
.PHONY: unittest-lang
unittest-lang: $(BUILD)/host/test_bc
	$(BUILD)/host/test_bc

# 11/01/26 (the command-line suite, track text): what libsurf gained, against the host's libc, with surf_ names
# (tests/host/text_names.h after libsurf_names.h). No -fsanitize here: such a binary hangs under the devenv's emulation of
# i386; the sanitizer runs are made on the Mac with clang (docs/superpowers/plans/2026-11-01-cli-suite-text.md).
TEXT_HOST_FLAGS = -ffreestanding -fno-builtin -nostdinc -Iuser/include -include tests/host/libsurf_names.h \
                  -include tests/host/text_names.h -MMD -MP
$(BUILD)/host/text/%.o: user/libsurf/%.c tests/host/libsurf_names.h tests/host/text_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(TEXT_HOST_FLAGS) -c $< -o $@
$(BUILD)/host/text/regex.o: user/include/regex.h
$(BUILD)/host/text/math.o: user/include/math.h
$(BUILD)/host/test_regex: tests/host/test_regex.c user/include/regex.h $(BUILD)/host/text/regex.o $(BUILD)/host/libsurf/ctype.o \
                          $(BUILD)/host/libsurf/string.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_regex.c $(filter %.o,$^) -o $@
$(BUILD)/host/test_strtod: tests/host/test_strtod.c $(BUILD)/host/libsurf/strtod.o $(BUILD)/host/libsurf/printf.o \
                           $(BUILD)/host/libsurf/ctype.o $(BUILD)/host/libsurf/string.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_strtod.c $(filter %.o,$^) -o $@
$(BUILD)/host/test_libm: tests/host/test_libm.c user/bin/libm_grid.h $(BUILD)/host/text/math.o $(BUILD)/host/libsurf/strtod.o \
                         $(BUILD)/host/libsurf/ctype.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_libm.c $(filter %.o,$^) -lm -o $@
$(BUILD)/host/test_getopt: tests/host/test_getopt.c $(BUILD)/host/text/getopt.o $(BUILD)/host/libsurf/string.o \
                           $(BUILD)/host/libsurf/ctype.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_getopt.c $(filter %.o,$^) -o $@
# stage 2: sed and grep as programs of the host, against the real ones (tests/test_sed.py), and sed on the simulated file system,
# for -i and w when writes and renames fail (tests/host/test_sedsave.c)
TOOLHOST_DEPS = tests/host/toolhost/surf.h tests/host/toolhost/regex.h tests/host/toolhost/shim.c $(BUILD)/host/text/regex.o \
                $(BUILD)/host/libsurf/ctype.o
$(BUILD)/host/sed-host: user/bin/sed.c user/bin/saveutil.h $(TOOLHOST_DEPS)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Wno-unused-function -Itests/host/toolhost user/bin/sed.c tests/host/toolhost/shim.c $(filter %.o,$^) -o $@
$(BUILD)/host/grep-host: user/bin/grep.c user/bin/lineutil.h $(TOOLHOST_DEPS)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Wno-unused-function -Itests/host/toolhost user/bin/grep.c tests/host/toolhost/shim.c $(filter %.o,$^) -o $@
$(BUILD)/host/sim/sed_bridge.o: user/bin/sed.c user/bin/saveutil.h tests/host/text_names.h
$(BUILD)/host/test_sedsave: tests/host/test_sedsave.c tests/host/sim_fs.h $(BUILD)/host/sim/sed_bridge.o $(BUILD)/host/sim/sim_fs.o \
                            $(BUILD)/host/text/regex.o $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_sedsave.c $(filter %.o,$^) -o $@
unittest: unittest-text
.PHONY: unittest-text
unittest-text: $(BUILD)/host/test_regex $(BUILD)/host/test_strtod $(BUILD)/host/test_libm $(BUILD)/host/test_getopt \
               $(BUILD)/host/test_sedsave $(BUILD)/host/sed-host $(BUILD)/host/grep-host
	$(BUILD)/host/test_regex
	$(BUILD)/host/test_strtod
	$(BUILD)/host/test_libm
	$(BUILD)/host/test_getopt
	$(BUILD)/host/test_sedsave
	$(PYTHON) tests/test_sed.py $(BUILD)/host/sed-host $(BUILD)/host/grep-host

# 11/01/26 (the command-line suite, track lang): awk, a program of several files in user/awk/. tests/host/test_awk.c
# runs all of them as they are, main.c too, each run in a fork of its own, with libsurf's regular expressions
# (tests/host/awk/regex.h) and the test's memory and commands (tests/host/awk_host.h). No sanitizer build here: the test's
# header says how to run them on the Mac.
AWK_SRC      = $(wildcard user/awk/*.c)
AWK_OBJ      = $(AWK_SRC:user/awk/%.c=$(BUILD)/user/awk/%.o)
AWK_HOST_OBJ = $(AWK_SRC:user/awk/%.c=$(BUILD)/host/awk/%.o)
DEPS        += $(AWK_OBJ:.o=.d)
$(BUILD)/user/awk/%.o: user/awk/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/awk: $(AWK_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(AWK_OBJ) $(USER_LIB)

$(BUILD)/host/awk/%.o: user/awk/%.c user/awk/awk.h tests/host/awk_host.h tests/host/awk/regex.h user/include/regex.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/awk -Iuser/awk -include tests/host/awk_host.h -c $< -o $@

$(BUILD)/host/test_awk: tests/host/test_awk.c tests/host/awk/table.inc $(AWK_HOST_OBJ) $(BUILD)/host/text/regex.o \
                        $(BUILD)/host/libsurf/ctype.o $(BUILD)/host/libsurf/string.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_awk.c $(filter %.o,$^) -lm -o $@

unittest: unittest-lang-awk
.PHONY: unittest-lang-awk
unittest-lang-awk: $(BUILD)/host/test_awk
	$(BUILD)/host/test_awk

# 11/01/26 (the command-line suite, track diff): diff, patch and the small utilities. diff and patch are linked from
# user/diff/, and cal with the Clock's arithmetic. Their tests: tests/host/test_diff.c, user/diff/ as it is, at SurfOS's ABI, and
# again with hashes that collide (test_diff_weak); tests/test_cli_diff.py, each tool as it is, built over the host's C
# library (tests/host/cli/cli_host.h), beside the real ones. Sanitized runs are tests/host/cli/mac-sanitize.sh, on the Mac.
DIFF_LIB_OBJ  = $(addprefix $(BUILD)/user/diff/,dcore.o dinput.o dfile.o dout.o)
PATCH_LIB_OBJ = $(addprefix $(BUILD)/user/diff/,dinput.o phunk.o papply.o)
$(BUILD)/user/diff/%.o: user/diff/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/diff: $(BUILD)/user/obj/diff.o $(DIFF_LIB_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(DIFF_LIB_OBJ) $(USER_LIB)
$(BUILD)/user/bin/patch: $(BUILD)/user/obj/patch.o $(PATCH_LIB_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(PATCH_LIB_OBJ) $(USER_LIB)
$(BUILD)/user/bin/cal: $(BUILD)/user/obj/cal.o $(BUILD)/user/wclock/clock.o $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(BUILD)/user/wclock/clock.o $(USER_LIB)
-include $(wildcard $(BUILD)/user/diff/*.d)

CLID_TOOLS     = cmp comm join paste fold nl rev basename dirname od base64 strings file tree
CLID_HOSTFLAGS = $(filter-out -m32,$(HOSTFLAGS)) -include tests/host/cli/cli_host.h -Itests/host/cli
CLID_DEPS      = tests/host/cli/cli_host.h tests/host/cli/surf.h user/diff/cli.h user/bin/lineutil.h user/bin/fileutil.h user/bin/saveutil.h
CLID_DIFF_SRC  = user/diff/dcore.c user/diff/dinput.c user/diff/dfile.c user/diff/dout.c
CLID_PATCH_SRC = user/diff/dinput.c user/diff/phunk.c user/diff/papply.c
$(CLID_TOOLS:%=$(BUILD)/host/cli/%): $(BUILD)/host/cli/%: user/bin/%.c $(CLID_DEPS)
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(CLID_HOSTFLAGS) $< -o $@
$(BUILD)/host/cli/cal: user/bin/cal.c user/wclock/clock.c user/wclock/clock.h $(CLID_DEPS)
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(CLID_HOSTFLAGS) user/bin/cal.c user/wclock/clock.c -o $@
$(BUILD)/host/cli/diff: user/bin/diff.c $(CLID_DIFF_SRC) user/diff/diff.h user/diff/dcore.h user/diff/dinput.h $(CLID_DEPS)
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(CLID_HOSTFLAGS) user/bin/diff.c $(CLID_DIFF_SRC) -o $@
$(BUILD)/host/cli/patch: user/bin/patch.c $(CLID_PATCH_SRC) user/diff/patch.h user/diff/dinput.h $(CLID_DEPS)
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(CLID_HOSTFLAGS) user/bin/patch.c $(CLID_PATCH_SRC) -o $@
CLID_TEST_SRC  = tests/host/test_diff.c $(sort $(CLID_DIFF_SRC) $(CLID_PATCH_SRC))
$(BUILD)/host/test_diff: $(CLID_TEST_SRC) user/diff/diff.h user/diff/dcore.h user/diff/dinput.h user/diff/patch.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(CLID_TEST_SRC) -o $@
$(BUILD)/host/test_diff_weak: $(CLID_TEST_SRC) user/diff/diff.h user/diff/dcore.h user/diff/dinput.h user/diff/patch.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -DD_HASH_MASK=3 $(CLID_TEST_SRC) -o $@
unittest: unittest-diff
.PHONY: unittest-diff
unittest-diff: $(BUILD)/host/test_diff $(BUILD)/host/test_diff_weak $(CLID_TOOLS:%=$(BUILD)/host/cli/%) $(BUILD)/host/cli/cal \
               $(BUILD)/host/cli/diff $(BUILD)/host/cli/patch
	$(BUILD)/host/test_diff
	$(BUILD)/host/test_diff_weak
	python3 tests/test_cli_diff.py $(BUILD)/host/cli

# 11/01/26 (the command-line suite, track fsck): the checker, fs/fat_check.c as it is but for its allocator, which the test
# counts and refuses, with the block cache, FAT and mkfs of test_fatfs (tests/host/test_fsck.c). No sanitizer here: they
# run on the Mac, with clang (the account says how): a -fsanitize build under the devenv's qemu-i386 hangs
FSCK_OBJ = $(BUILD)/host/fsck/fs/fat_check.o
$(FSCK_OBJ): fs/fat_check.c include/fs/fat_check.h tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fsck test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) -Dkalloc=fsck_kalloc -Dkcalloc=fsck_kcalloc -Dkfree=fsck_kfree -c $< -o $@
$(BUILD)/host/test_fsck: tests/host/test_fsck.c tests/host/test_fatfs.c include/fs/fat_check.h $(FSCK_OBJ) $(FATFS_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(FATFS_FLAGS) tests/host/test_fsck.c $(FSCK_OBJ) $(FATFS_OBJ) $(HOSTLIB_OBJ) -o $@
unittest: unittest-fsck
.PHONY: unittest-fsck
unittest-fsck: $(BUILD)/host/test_fsck
	$(BUILD)/host/test_fsck

# the command, shell/fsckcmd.c, over a device layer the test scripts; its printf() renamed so that the test keeps the host's
$(BUILD)/host/kernel/shell/fsckcmd_test.o: shell/fsckcmd.c tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fsck command test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -Dprintf=fsck_printf -c $< -o $@
$(BUILD)/host/test_fsckcmd: tests/host/test_fsckcmd.c $(BUILD)/host/kernel/shell/fsckcmd_test.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
unittest: unittest-fsckcmd
.PHONY: unittest-fsckcmd
unittest-fsckcmd: $(BUILD)/host/test_fsckcmd
	$(BUILD)/host/test_fsckcmd

# 11/02/26 (the third review): how far a look makes the kernel heap grow, fs/fat_check.c over mm/kalloc.c as it is, the
# heap in the test's array as test_kalloc has it (tests/host/test_fsckheap.c)
$(BUILD)/host/fsckheap/fs/fat_check.o: fs/fat_check.c include/fs/fat_check.h tests/host/surf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (fsck heap test)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(KALLOC_FLAGS) -c $< -o $@
$(BUILD)/host/test_fsckheap: tests/host/test_fsckheap.c tests/host/kalloc_host.h include/fs/fat_check.h \
                             $(BUILD)/host/fsckheap/fs/fat_check.o $(BUILD)/host/kalloc/mm/kalloc.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(KALLOC_FLAGS) $(filter %.c %.o,$^) -o $@
unittest: unittest-fsckheap
.PHONY: unittest-fsckheap
unittest-fsckheap: $(BUILD)/host/test_fsckheap
	$(BUILD)/host/test_fsckheap

# 11/01/26 (the command-line suite, track net): telnet and ftp, each a program of several files, with its protocol and
# its session host-tested. ftp links ftpd's protocol module (user/ftpd/ftp.c) as it is; tests/host/telnetc and ftpc hold
# the simulated kernels. Each test's main.c is built apart, for -Dmain. No sanitizer here: a -m32 binary built with
# -fsanitize hangs under this image's qemu-i386, so those runs are by hand, with clang on the Mac
# (docs/superpowers/plans/2026-11-01-cli-suite-net.md says how)
TELNET_SRC   = $(wildcard user/telnet/*.c)
TELNET_OBJ   = $(TELNET_SRC:user/telnet/%.c=$(BUILD)/user/telnet/%.o)
FTP_SRC      = $(wildcard user/ftp/*.c)
FTP_OBJ      = $(FTP_SRC:user/ftp/%.c=$(BUILD)/user/ftp/%.o)
$(BUILD)/user/telnet/%.o: user/telnet/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/telnet: $(TELNET_OBJ) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(TELNET_OBJ) $(USER_LIB)
$(BUILD)/user/ftp/%.o: user/ftp/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(BUILD)/user/bin/ftp: $(FTP_OBJ) $(BUILD)/user/ftpd/ftp.o $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(FTP_OBJ) $(BUILD)/user/ftpd/ftp.o $(USER_LIB)
-include $(wildcard $(BUILD)/user/telnet/*.d $(BUILD)/user/ftp/*.d)
TELNETC_SRC  = user/telnet/tnclient.c user/telnet/session.c user/telnetd/telnet.c
FTPCS_SRC    = user/ftp/ftpclient.c user/ftp/session.c user/ftp/commands.c user/ftpd/ftp.c
$(BUILD)/host/test_telnetc: tests/host/test_telnetc.c tests/host/telnetc/sim.h tests/host/telnetc/surf.h user/telnet/main.c \
                            user/telnet/tnclient.h user/telnet/tnsession.h user/telnetd/telnet.h $(TELNETC_SRC)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/telnetc -Dmain=telnet_main -c user/telnet/main.c -o $@.main.o
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/telnet -Itests/host/telnetc tests/host/test_telnetc.c $(TELNETC_SRC) $@.main.o -o $@
$(BUILD)/host/test_ftpc: tests/host/test_ftpc.c user/ftp/ftpclient.c user/ftp/ftpclient.h user/ftpd/ftp.c user/ftpd/ftp.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/ftp tests/host/test_ftpc.c user/ftp/ftpclient.c user/ftpd/ftp.c -o $@
$(BUILD)/host/test_ftpcs: tests/host/test_ftpcs.c tests/host/ftpc/sim.h tests/host/ftpc/surf.h user/ftp/main.c user/ftp/ftpclient.h \
                          user/ftp/ftpsession.h user/ftp/ftpcommands.h user/ftpd/ftp.h user/bin/saveutil.h $(FTPCS_SRC)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/ftpc -Dmain=ftp_main -c user/ftp/main.c -o $@.main.o
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/ftpc tests/host/test_ftpcs.c $(FTPCS_SRC) $@.main.o -o $@
unittest: unittest-net
.PHONY: unittest-net
unittest-net: $(BUILD)/host/test_telnetc $(BUILD)/host/test_ftpc $(BUILD)/host/test_ftpcs
	$(BUILD)/host/test_telnetc
	$(BUILD)/host/test_ftpc
	$(BUILD)/host/test_ftpcs

# 11/05/26 (the desktop applications, track desk): the registry, Apps > Programs, Files' Open with, screenshots and the
# preferences (tests/host/test_guidesk.c, against gui_fake.c), and every .app file of rootfs/apps/ read as the desktop reads it
unittest: unittest-desk
.PHONY: unittest-desk
unittest-desk: $(BUILD)/host/test_guidesk
	$(BUILD)/host/test_guidesk $(wildcard rootfs/apps/*.app)
# 11/05/26 (track desk, the review of stage 2): the keyboard's scan codes, their prefix and repeat (surfos/keyscan.h)
unittest: unittest-desk-keys
.PHONY: unittest-desk-keys
unittest-desk-keys: $(BUILD)/host/test_keyscan
	$(BUILD)/host/test_keyscan
$(BUILD)/host/test_keyscan: tests/host/test_keyscan.c include/surfos/keyscan.h
	@mkdir -p $(dir $@)
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_keyscan.c -o $@

# 11/05/26 (the desktop applications, track img): libsurf's pictures, user/libsurf/image*.c (the decoders moved there from
# user/wundertow/, and the encoders), on the host with Undertow's test allocator, so that a test counts what they hold
# and fails any allocation; with libsurf's inflate, deflate and CRC-32. test_wundertow_image (with Wundertow's tests)
# reads pictures with them; test_image_save writes pictures and reads them again, and tests/test_image_files.py reads
# what it writes with Python's zlib (and with sips, on the Mac). Sanitizer runs are by hand, on the Mac
# (docs/superpowers/plans/2026-11-05-desktop-apps-img.md).
IMG_HOSTFLAGS = $(UT_HOSTFLAGS) -idirafter user/include
IMG_HOST_NAMES = image.o image_bmp.o image_gif.o image_png.o image_jpeg.o image_scale.o image_save.o inflate.o deflate.o \
                 crc32.o
IMG_HOST = $(addprefix $(BUILD)/host/img/,$(IMG_HOST_NAMES))
$(BUILD)/host/img/%.o: user/libsurf/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(IMG_HOSTFLAGS) $(UT_ALLOC) -c $< -o $@
-include $(wildcard $(BUILD)/host/img/*.d)
$(BUILD)/host/test_image_save: tests/host/test_image_save.c $(IMG_HOST) $(BUILD)/host/undertow/alloc.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(IMG_HOSTFLAGS) $^ -o $@
unittest: unittest-img
.PHONY: unittest-img
# 11/05/26 (stage 2): wview's model, user/wview/view.c and folder.c as they are (they make no system calls)
$(BUILD)/host/test_wview: tests/host/test_wview.c user/wview/view.c user/wview/folder.c user/wview/view.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wview tests/host/test_wview.c user/wview/view.c user/wview/folder.c -o $@
unittest-img: $(BUILD)/host/test_image_save $(USER_LIB) $(BUILD)/host/test_wview $(BUILD)/user/bin/wview \
              $(BUILD)/host/test_wundertow_image
	$(BUILD)/host/test_image_save
	$(PYTHON) tests/test_image_files.py $(BUILD)/host/test_image_save
	$(BUILD)/host/test_wview
	$(PYTHON) tests/test_image_jpeg.py $(BUILD)/host/test_wundertow_image tests/fixtures
# 11/05/26 (the desktop applications, track kit): the window toolkit (gk.h) and its demonstration, on the fake desktop
$(BUILD)/host/gk/%.o: user/libsurf/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (gk)"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -MMD -MP -c $< -o $@
$(BUILD)/host/gk/gk_fake.o: tests/host/gk_fake.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -MMD -MP -c $< -o $@
-include $(wildcard $(BUILD)/host/gk/*.d)
$(BUILD)/host/test_gk: tests/host/test_gk.c tests/host/gk_fake.h user/include/gk.h $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) tests/host/test_gk.c $(GK_HOST_OBJ) -o $@
$(BUILD)/host/test_wkit: tests/host/test_wkit.c tests/host/gk_fake.h user/wkit/demo.c user/wkit/demo.h $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wkit tests/host/test_wkit.c user/wkit/demo.c $(GK_HOST_OBJ) -o $@
# 11/09/26 (the review): libgui and the toolkit again, every free() of theirs through test_gksecret.c's gks_free(),
# which looks for a secret in each block that goes, and every malloc() through gks_malloc(), which can fail one
GK_SECRET_OBJ = $(patsubst user/libsurf/%.c,$(BUILD)/host/gks/%.o,user/libsurf/gui.c $(wildcard user/libsurf/gk*.c))
$(BUILD)/host/gks/%.o: user/libsurf/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (gk, frees looked at)"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Dfree=gks_free -Dmalloc=gks_malloc -MMD -MP -c $< -o $@
-include $(wildcard $(BUILD)/host/gks/*.d)
$(BUILD)/host/test_gksecret: tests/host/test_gksecret.c tests/host/gk_fake.h $(GK_SECRET_OBJ) $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) tests/host/test_gksecret.c $(GK_SECRET_OBJ) \
	    $(filter-out $(BUILD)/host/gk/%,$(GK_HOST_OBJ)) $(BUILD)/host/gk/gk_fake.o -o $@
unittest: unittest-kit
.PHONY: unittest-kit
unittest-kit: $(BUILD)/host/test_gk $(BUILD)/host/test_wkit $(BUILD)/host/test_gksecret
	$(BUILD)/host/test_gk
	$(BUILD)/host/test_wkit
	$(BUILD)/host/test_gksecret

# 11/05/26 (the desktop applications, track sheet): the Spreadsheet's model (numbers, formulas, recalculation, the
# history, the files, the grid's logic) and its window on the fake desktop. SSE2's doubles at -m32 too, and no multiply
# and add fused into one, so that the host computes the bits SurfOS does
WSHEET_MODEL     = $(addprefix user/wsheet/,cells.c number.c formula.c eval.c recalc.c edit.c files.c view.c)
WSHEET_HOSTFLAGS = $(if $(HOST32),-msse2 -mfpmath=sse) -ffp-contract=off -Iuser/wsheet
$(BUILD)/host/test_wsheet: tests/host/test_wsheet.c $(WSHEET_MODEL) $(wildcard user/wsheet/*.h)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(WSHEET_HOSTFLAGS) tests/host/test_wsheet.c $(WSHEET_MODEL) -lm -o $@
$(BUILD)/host/test_wsheet_win: tests/host/test_wsheet_win.c tests/host/gk_fake.h $(WSHEET_MODEL) user/wsheet/app.c \
                               $(wildcard user/wsheet/*.h) $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) $(WSHEET_HOSTFLAGS) tests/host/test_wsheet_win.c $(WSHEET_MODEL) user/wsheet/app.c \
	    $(GK_HOST_OBJ) -lm -o $@
unittest: unittest-sheet
.PHONY: unittest-sheet
unittest-sheet: $(BUILD)/host/test_wsheet $(BUILD)/host/test_wsheet_win
	$(BUILD)/host/test_wsheet
	$(BUILD)/host/test_wsheet_win
# 11/05/26 (the desktop applications, track chat): Chat's model against hostile, split and oversized servers, every
# allocation failing in turn (its files built with tests/host/wchat_alloc.h ahead), and its window on the fake desktop
# with the helper played by the test. The sanitizer runs are the Mac's, by hand (the track's account)
WCHAT_MODEL   = $(addprefix user/wchat/,irc.c ircfmt.c chat.c recv.c input.c link.c)
$(BUILD)/host/wchat/%.o: user/wchat/%.c tests/host/wchat_alloc.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (wchat)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -include tests/host/wchat_alloc.h -MMD -MP -c $< -o $@
-include $(wildcard $(BUILD)/host/wchat/*.d)
$(BUILD)/host/test_wchat: tests/host/test_wchat.c $(WCHAT_MODEL:user/wchat/%.c=$(BUILD)/host/wchat/%.o)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wchat $^ -o $@
$(BUILD)/host/test_wchatwin: tests/host/test_wchatwin.c tests/host/gk_fake.h user/wchat/window.c $(WCHAT_MODEL) \
                             $(wildcard user/wchat/*.h) $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wchat tests/host/test_wchatwin.c user/wchat/window.c $(WCHAT_MODEL) $(GK_HOST_OBJ) \
		-o $@
unittest: unittest-chat
.PHONY: unittest-chat
unittest-chat: $(BUILD)/host/test_wchat $(BUILD)/host/test_wchatwin
	$(BUILD)/host/test_wchat
	$(BUILD)/host/test_wchatwin
# 11/05/26 (the desktop applications, track games): Mines, Solitaire and Swell, their rules and their windows' models
# (test_wmines, test_wsolitaire, test_wswell: plain C, the host's library), and their windows on the fake desktop
# (test_*_window: with the toolkit, $(GK_HOST_FLAGS) and $(GK_HOST_OBJ)); tests/games-sanitize.sh runs them all under
# AddressSanitizer and UBSan on the Mac
GAMES_TESTS = $(addprefix $(BUILD)/host/,test_wmines test_wsolitaire test_wswell test_wmines_window \
                test_wsolitaire_window test_wswell_window)
$(BUILD)/host/test_wmines: tests/host/test_wmines.c user/wmines/mines.c user/wmines/view.c user/wmines/mines.h \
                           user/wmines/view.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wmines tests/host/test_wmines.c user/wmines/mines.c user/wmines/view.c -o $@
$(BUILD)/host/test_wsolitaire: tests/host/test_wsolitaire.c user/wsolitaire/klondike.c user/wsolitaire/table.c \
                               user/wsolitaire/klondike.h user/wsolitaire/table.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wsolitaire tests/host/test_wsolitaire.c user/wsolitaire/klondike.c \
	    user/wsolitaire/table.c -o $@
$(BUILD)/host/test_wswell: tests/host/test_wswell.c user/wswell/swell.c user/wswell/view.c user/wswell/swell.h \
                           user/wswell/view.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wswell tests/host/test_wswell.c user/wswell/swell.c user/wswell/view.c -o $@
$(BUILD)/host/test_wmines_window: tests/host/test_wmines_window.c tests/host/gk_fake.h $(wildcard user/wmines/*.[ch]) \
                                  $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wmines tests/host/test_wmines_window.c user/wmines/window.c user/wmines/view.c \
	    user/wmines/mines.c $(GK_HOST_OBJ) -o $@
$(BUILD)/host/test_wsolitaire_window: tests/host/test_wsolitaire_window.c tests/host/gk_fake.h \
                                      $(wildcard user/wsolitaire/*.[ch]) $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wsolitaire tests/host/test_wsolitaire_window.c user/wsolitaire/window.c \
	    user/wsolitaire/table.c user/wsolitaire/klondike.c $(GK_HOST_OBJ) -o $@
$(BUILD)/host/test_wswell_window: tests/host/test_wswell_window.c tests/host/gk_fake.h $(wildcard user/wswell/*.[ch]) \
                                  $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wswell tests/host/test_wswell_window.c user/wswell/window.c user/wswell/view.c \
	    user/wswell/swell.c $(GK_HOST_OBJ) -o $@
unittest: unittest-games
.PHONY: unittest-games
unittest-games: $(GAMES_TESTS)
	$(BUILD)/host/test_wmines
	$(BUILD)/host/test_wsolitaire
	$(BUILD)/host/test_wswell
	$(BUILD)/host/test_wmines_window
	$(BUILD)/host/test_wsolitaire_window
	$(BUILD)/host/test_wswell_window
# 12/10/26 (the games pack): Snake, Sudoku, Chess and the Text Adventure, their rules (test_wsnake, test_wsudoku,
# test_wchess; test_wstory the Z-machine and its screen, with the stories tools/zstory.py makes into build/host/stories)
# and their windows on the fake desktop (test_*_window; the Text Adventure's files.c with tests/host/wpaint_host.h, whose
# file calls fail on request); the stories in rootfs/share/stories must be what tools/zstory.py makes.
# tests/games-pack-sanitize.sh runs them all under AddressSanitizer and UBSan on the Mac
GAMESPACK_TESTS = $(foreach g,$(GAMESPACK),$(BUILD)/host/test_$(g) $(BUILD)/host/test_$(g)_window)
GAMESPACK_RULES_wsnake  = user/wsnake/snake.c
GAMESPACK_RULES_wsudoku = user/wsudoku/sudoku.c
GAMESPACK_RULES_wchess  = user/wchess/chess.c user/wchess/engine.c
GAMESPACK_RULES_wstory  = user/wstory/zmachine.c user/wstory/screen.c
define GAMESPACK_TEST
$(BUILD)/host/test_$(1): tests/host/test_$(1).c $$(wildcard user/$(1)/*.h) $$(GAMESPACK_RULES_$(1))
	@mkdir -p $$(dir $$@)
	@echo "HOSTLD $$@"
	$$(Q)$$(HOSTCC) $$(HOSTFLAGS) -Iuser/$(1) tests/host/test_$(1).c $$(GAMESPACK_RULES_$(1)) -o $$@
endef
define GAMESPACK_WINDOW_TEST
$(BUILD)/host/test_$(1)_window: tests/host/test_$(1)_window.c tests/host/gk_fake.h $$(wildcard user/$(1)/*.[ch]) \
                                $$(GK_HOST_OBJ)
	@echo "HOSTLD $$@"
	$$(Q)$$(HOSTCC) $$(GK_HOST_FLAGS) -Iuser/$(1) tests/host/test_$(1)_window.c user/$(1)/window.c \
	    $$(GAMESPACK_RULES_$(1)) $$(GK_HOST_OBJ) -o $$@
endef
$(foreach g,$(GAMESPACK),$(eval $(call GAMESPACK_TEST,$(g))))
$(foreach g,wsnake wsudoku wchess,$(eval $(call GAMESPACK_WINDOW_TEST,$(g))))
$(BUILD)/host/wstory/files.o: user/wstory/files.c user/wstory/window.h user/bin/saveutil.h tests/host/wpaint_host.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (wstory)"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wstory -Iuser/bin -include tests/host/wpaint_host.h -c $< -o $@
$(BUILD)/host/test_wstory_window: tests/host/test_wstory_window.c tests/host/gk_fake.h $(wildcard user/wstory/*.[ch]) \
                                  $(BUILD)/host/wstory/files.o $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wstory -Itests/host tests/host/test_wstory_window.c user/wstory/window.c \
	    $(GAMESPACK_RULES_wstory) $(BUILD)/host/wstory/files.o $(GK_HOST_OBJ) -o $@
unittest: unittest-gamespack
.PHONY: unittest-gamespack
unittest-gamespack: $(GAMESPACK_TESTS)
	python3 tools/zstory.py $(BUILD)/host/stories
	python3 tools/zstory.py --check rootfs/share/stories/tidepool.z3 rootfs/share/stories/tidepool.z5
	$(BUILD)/host/test_wsnake
	$(BUILD)/host/test_wsudoku
	$(BUILD)/host/test_wchess
	$(BUILD)/host/test_wstory $(BUILD)/host/stories
	$(BUILD)/host/test_wsnake_window
	$(BUILD)/host/test_wsudoku_window
	$(BUILD)/host/test_wchess_window
	$(BUILD)/host/test_wstory_window $(BUILD)/host/stories
# 11/05/26 (the desktop applications, track settings)
# SYS_netctl's kernel side, kernel/netctl.c as it is with stand-ins for the station, the network manager, DHCP and
# memory, linked with the real net/netcfg.c, the SSID's text (net/wlan/ieee80211.c) and the supplicant's PBKDF2
# (net/wlan/wpa.c, lib/crypto/ but its random.c): its objects by their paths, since their variables come further down
NETCTL_HOST_OBJ = $(addprefix $(BUILD)/host/kernel/,net/netcfg.o net/wlan/ieee80211.o net/wlan/wpa.o) \
                  $(patsubst %.c,$(BUILD)/host/kernel/%.o,$(filter-out lib/crypto/random.c,$(wildcard lib/crypto/*.c))) \
                  $(HOSTLIB_OBJ)
$(BUILD)/host/test_netctl: HOSTKERN_FLAGS += -fgnu89-inline
$(BUILD)/host/test_netctl: tests/host/test_netctl.c kernel/netctl.c include/surfos/netctl.h $(NETCTL_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) tests/host/test_netctl.c $(NETCTL_HOST_OBJ) -o $@
# Settings' model against a simulated kernel (tests/host/wsettings_fake.h), and its window on the fake desktop
$(BUILD)/host/test_wsettings: tests/host/test_wsettings.c tests/host/wsettings_fake.h user/wsettings/settings.c \
                              user/wsettings/settings.h include/surfos/netctl.h
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/wsettings -Itests/host -idirafter user/include tests/host/test_wsettings.c \
	    user/wsettings/settings.c -o $@
$(BUILD)/host/test_wsettings_win: tests/host/test_wsettings_win.c tests/host/wsettings_fake.h tests/host/gk_fake.h \
                                  user/wsettings/window.c user/wsettings/window.h user/wsettings/settings.c \
                                  user/wsettings/settings.h include/surfos/netctl.h $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wsettings -Itests/host tests/host/test_wsettings_win.c user/wsettings/window.c \
	    user/wsettings/settings.c $(GK_HOST_OBJ) -o $@
unittest: unittest-settings
.PHONY: unittest-settings
unittest-settings: $(BUILD)/host/test_netctl $(BUILD)/host/test_wsettings $(BUILD)/host/test_wsettings_win
	$(BUILD)/host/test_netctl
	$(BUILD)/host/test_wsettings
	$(BUILD)/host/test_wsettings_win

# 11/05/26 (the desktop applications, track paint): Paint's model (test_wpaint) with the console's font; its files over
# libsurf's pictures (test_wpaint_files), with the tests' allocator, which counts and fails allocations, and
# tests/host/wpaint_host.h, which fails file calls on request; its window on the fake desktop (test_wpaint_window).
# Sanitizer runs are by hand, on the Mac (docs/superpowers/plans/2026-11-05-desktop-apps-paint.md)
WPAINT_HOSTFLAGS = $(HOSTFLAGS) -MMD -MP -Itests/host/undertow -Iuser/wpaint -idirafter user/include
WPAINT_HOST      = $(addprefix $(BUILD)/host/wpaint/,canvas.o history.o draw.o tools.o view.o)
WPAINT_FONT      = $(addprefix $(BUILD)/host/kernel/driver/,font8x16.o cp437.o)
$(BUILD)/host/wpaint/%.o: user/wpaint/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (wpaint)"
	$(Q)$(HOSTCC) $(WPAINT_HOSTFLAGS) $(UT_ALLOC) -c $< -o $@
$(BUILD)/host/wpaint/files.o: user/wpaint/files.c tests/host/wpaint_host.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (wpaint)"
	$(Q)$(HOSTCC) $(WPAINT_HOSTFLAGS) $(UT_ALLOC) -include tests/host/wpaint_host.h -Iuser/bin -c $< -o $@
$(BUILD)/host/wpaint/gk_%.o: user/wpaint/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (wpaint, gk)"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -MMD -MP -Iuser/wpaint -c $< -o $@
-include $(wildcard $(BUILD)/host/wpaint/*.d)
$(BUILD)/host/test_wpaint: tests/host/test_wpaint.c $(WPAINT_HOST) $(BUILD)/host/undertow/alloc.o $(WPAINT_FONT)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WPAINT_HOSTFLAGS) $^ -o $@
$(BUILD)/host/test_wpaint_files: tests/host/test_wpaint_files.c $(WPAINT_HOST) $(BUILD)/host/wpaint/files.o $(IMG_HOST) \
                                 $(BUILD)/host/undertow/alloc.o $(WPAINT_FONT)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WPAINT_HOSTFLAGS) -Itests/host $^ -o $@
$(BUILD)/host/test_wpaint_window: tests/host/test_wpaint_window.c tests/host/gk_fake.h $(BUILD)/host/wpaint/gk_window.o \
                                  $(BUILD)/host/wpaint/gk_panel.o $(WPAINT_HOST) $(BUILD)/host/wpaint/files.o $(IMG_HOST) \
                                  $(BUILD)/host/undertow/alloc.o $(GK_HOST_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Iuser/wpaint -Itests/host tests/host/test_wpaint_window.c \
	    $(filter %.o,$^) -o $@
unittest: unittest-paint
.PHONY: unittest-paint
unittest-paint: $(BUILD)/host/test_wpaint $(BUILD)/host/test_wpaint_files $(BUILD)/host/test_wpaint_window
	$(BUILD)/host/test_wpaint
	$(BUILD)/host/test_wpaint_files
	$(BUILD)/host/test_wpaint_window
# 11/05/26 (the desktop applications, track code): the Code Editor's host tests. Its model with libsurf's regular
# expressions (tests/host/wcode/regex.h gives them their surf_ names); its files on the simulated file system of
# tests/host/sim_fs.c, through tests/host/wcode_save_bridge.c; its window on the toolkit's fake desktop. No sanitizer
# build here: tests/host/wcode/mac-sanitize.sh runs them on the Mac with clang.
WCODE_MODEL   = $(filter-out user/wcode/main.c user/wcode/window.c user/wcode/fileio.c,$(wildcard user/wcode/*.c))
WCODE_HDRS    = $(wildcard user/wcode/*.h) tests/host/wcode/regex.h
WCODE_SIM_OBJ = $(addprefix $(BUILD)/host/wcsim/,text.o undo.o lex.o syntax.o doc.o fileio.o)
$(BUILD)/host/test_wcode: tests/host/test_wcode.c $(WCODE_MODEL) $(WCODE_HDRS) $(BUILD)/host/text/regex.o \
                          $(BUILD)/host/libsurf/ctype.o $(BUILD)/host/libsurf/string.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -DWC_UNDO_REALLOC=wc_test_realloc -DWC_APP_MALLOC=wc_test_malloc -Itests/host/wcode \
	    -Iuser/wcode tests/host/test_wcode.c $(WCODE_MODEL) $(filter %.o,$^) -o $@
$(BUILD)/host/wcsim/%.o: user/wcode/%.c $(WCODE_HDRS) user/bin/saveutil.h tests/host/sim_names.h tests/host/libsurf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (sim)"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(SIM_FLAGS) -Iuser/bin -c $< -o $@
$(BUILD)/host/wcsim/wcode_save_bridge.o: tests/host/wcode_save_bridge.c tests/host/wcode_sim.h $(WCODE_HDRS) \
                                         tests/host/sim_fs.h tests/host/sim_names.h tests/host/libsurf_names.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(SIM_FLAGS) -Iuser/wcode -Iuser/bin -c $< -o $@
$(BUILD)/host/test_wcode_save: tests/host/test_wcode_save.c tests/host/wcode_sim.h $(BUILD)/host/wcsim/wcode_save_bridge.o \
                               $(WCODE_SIM_OBJ) $(BUILD)/host/sim/sim_fs.o $(HOSTUSER_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) tests/host/test_wcode_save.c $(filter %.o,$^) -o $@
$(BUILD)/host/test_wcode_win: tests/host/test_wcode_win.c tests/host/gk_fake.h user/include/gk.h $(WCODE_MODEL) \
                              user/wcode/window.c $(WCODE_HDRS) $(GK_HOST_OBJ) $(BUILD)/host/text/regex.o \
                              $(BUILD)/host/libsurf/ctype.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(GK_HOST_FLAGS) -Itests/host/wcode -Iuser/wcode tests/host/test_wcode_win.c $(WCODE_MODEL) \
	    user/wcode/window.c $(GK_HOST_OBJ) $(BUILD)/host/text/regex.o $(BUILD)/host/libsurf/ctype.o -o $@
-include $(wildcard $(BUILD)/host/wcsim/*.d)
unittest: unittest-code
.PHONY: unittest-code
unittest-code: $(BUILD)/host/test_wcode $(BUILD)/host/test_wcode_save $(BUILD)/host/test_wcode_win
	$(BUILD)/host/test_wcode
	$(BUILD)/host/test_wcode_save
	$(BUILD)/host/test_wcode_win

# 11/22/26 (the C toolchain, the foundation): what the stages share, user/cc/tc.h: the buffer, the messages (a long
# one cut between characters, 11/30/26), the counted memory, a file read whole. Built as the header of
# tests/host/test_tc.c says, from tcbuf.c and tcfile.c as they are.
$(BUILD)/host/test_tc: tests/host/test_tc.c user/cc/tcbuf.c user/cc/tcfile.c user/cc/tc.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -std=c99 -Wextra -D_POSIX_C_SOURCE=200809L -Iuser/cc tests/host/test_tc.c user/cc/tcbuf.c user/cc/tcfile.c -o $@
unittest: unittest-tc
.PHONY: unittest-tc
unittest-tc: $(BUILD)/host/test_tc
	$(BUILD)/host/test_tc

# 11/22/26 (the C toolchain, track rt): libcc.a's divisions against the host's own (test_libcc). The functions are
# compiled under other names: on a 32-bit host the compiler's / is itself a call to __udivdi3, which must reach the
# host's library and not the code under test.
TC_RT_NAMES   = -D__udivmoddi4=cc_udivmoddi4 -D__divmoddi4=cc_divmoddi4 -D__udivdi3=cc_udivdi3 -D__umoddi3=cc_umoddi3 \
                -D__divdi3=cc_divdi3 -D__moddi3=cc_moddi3
$(BUILD)/host/test_libcc: tests/host/test_libcc.c $(TC_RT_SRC) user/cc/rt/libcc.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -std=c99 -Iuser/cc/rt $(TC_RT_NAMES) tests/host/test_libcc.c $(TC_RT_SRC) -o $@
unittest: unittest-tc-rt
.PHONY: unittest-tc-rt
unittest-tc-rt: $(BUILD)/host/test_libcc
	$(BUILD)/host/test_libcc

# 11/22/26 (the C toolchain, track rt): the sysroot's headers stand by themselves: every one of them through a
# preprocessor that is given the copy and nothing else (tests/cc/test_sysroot.py)
unittest-tc-rt: unittest-tc-rt-sysroot
.PHONY: unittest-tc-rt-sysroot
unittest-tc-rt-sysroot:
	HOSTCC="$(HOSTCC)" SYSROOT_LIBM="$(TC_RT_LIBM)" $(PYTHON) tests/cc/test_sysroot.py
# 11/25/26: the test looks at the sysroot's libm.a where the build's ar is GNU's (the Mac's makes no archive without
# a member, and the sysroot is never built there)
TC_RT_LIBM    = $(if $(filter Linux,$(shell uname -s)),$(USER_LIBM))
unittest-tc-rt-sysroot: $(TC_RT_LIBM)

# 11/22/26 (the C toolchain, track rt): the corpus of tests/cc/ through its harness, tests/cc/run.py (tests/cc/README
# says what a test is and how its expected output is made). It runs where i386 Linux programs do (the build's
# Docker container): libsurf on the Linux shim of tests/cc/linuxrt/ (libsurf.a with the shim's syscalls.o in the
# place of its own and of sysgate.o, which must define every name the two do), the shim's own check, started with
# no descriptor but the first three as SurfOS starts a program (tests/cc/linuxrt/clean.py) (SurfOS's limits kept:
# 16 descriptors, 128 MB, 4 MB of stack, which "selftest stack" must not outlive; setjmp's registers; libcc.a's six
# functions linked without libgcc), then every test three times: by GCC against glibc, whose output must be what
# the corpus keeps and the same under GCC's checks for undefined behaviour, and through the harness with GNU's
# tools standing in for the toolchain's (tests/cc/gnu/), at -O0 and at -O2. On the Mac it says that it is skipped.
# make test-tc-rt-surfos runs the corpus on SurfOS in QEMU instead, against the headers and libraries as the
# initrd has them (a boot; not part of unittest or test-all).
TC_I386      := $(if $(HOST32),$(shell uname -sm | grep -Eq '^Linux (x86_64|i[3-6]86)$$' && echo yes))
TC_LINUXRT    = $(BUILD)/host/tc/linuxrt
TC_LINUXRT_LIBS = $(TC_LINUXRT)/crt0.o $(TC_LINUXRT)/libsurf.a $(TC_LINUXRT)/libcc.a $(TC_LINUXRT)/libm.a
$(TC_LINUXRT)/%.o: tests/cc/linuxrt/%.S
	@mkdir -p $(dir $@)
	@echo "UAS  $<"
	$(Q)$(CC) $(ASFLAGS) -c $< -o $@
$(TC_LINUXRT)/%.o: tests/cc/linuxrt/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) -c $< -o $@
$(TC_LINUXRT)/libsurf.a: $(USER_LIB) $(TC_LINUXRT)/syscalls.o
	@echo "AR   $@"
	$(Q)$(NM) -g --defined-only $(BUILD)/user/lib/user/libsurf/syscalls.o $(BUILD)/user/lib/user/libsurf/sysgate.o \
		| sed -n 's/^[0-9a-f]* [A-Z] //p' | sort > $(TC_LINUXRT)/names.surfos
	$(Q)$(NM) -g --defined-only $(TC_LINUXRT)/syscalls.o | sed 's/.* //' | sort > $(TC_LINUXRT)/names.linux
	$(Q)missing="$$(comm -23 $(TC_LINUXRT)/names.surfos $(TC_LINUXRT)/names.linux | tr '\n' ' ')"; test -z "$$missing" \
		|| { echo "tests/cc/linuxrt/syscalls.c does not define what user/libsurf/syscalls.c does: $$missing"; exit 1; }
	$(Q)cp $(USER_LIB) $@.new && $(AR) d $@.new syscalls.o sysgate.o && $(AR) rs $@.new $(TC_LINUXRT)/syscalls.o && mv $@.new $@
$(TC_LINUXRT)/libcc.a: $(USER_LIBCC)
	@mkdir -p $(dir $@)
	$(Q)cp $< $@
$(TC_LINUXRT)/libm.a: $(USER_LIBM)
	@mkdir -p $(dir $@)
	$(Q)cp $< $@
$(TC_LINUXRT)/selftest: $(TC_LINUXRT)/selftest.o $(TC_LINUXRT)/regs.o $(TC_LINUXRT_LIBS) user/user.ld
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(TC_LINUXRT)/crt0.o $(TC_LINUXRT)/selftest.o \
		$(TC_LINUXRT)/regs.o $(TC_LINUXRT)/libsurf.a $(TC_LINUXRT)/libcc.a
-include $(wildcard $(TC_LINUXRT)/*.d)
unittest-tc-rt: unittest-tc-rt-corpus
.PHONY: unittest-tc-rt-corpus test-tc-rt-surfos tc-rt-expected
ifeq ($(TC_I386),yes)
unittest-tc-rt-corpus: $(TC_LINUXRT)/selftest $(TC_LINUXRT_LIBS)
	@mkdir -p $(TC_LINUXRT)/run
	cd $(TC_LINUXRT)/run && { LINUXRT_WORD=seen $(PYTHON) $(CURDIR)/tests/cc/linuxrt/clean.py ../selftest one "two words" < /dev/null > ../selftest.out; echo "[status $$?]" >> ../selftest.out; }
	@cat $(TC_LINUXRT)/selftest.out
	@grep -q '^LINUXRT PASS$$' $(TC_LINUXRT)/selftest.out && grep -q '^\[status 0\]$$' $(TC_LINUXRT)/selftest.out
	@cd $(TC_LINUXRT)/run && { $(PYTHON) $(CURDIR)/tests/cc/linuxrt/clean.py ../selftest stack > ../selftest-stack.out 2>&1; test $$? -ge 128; } \
		&& echo "selftest stack: ended by the 4 MB limit, as on SurfOS" \
		|| { echo "selftest stack: 6 MB of stack did not end the program"; cat ../selftest-stack.out; exit 1; }
	$(PYTHON) tests/cc/run.py --oracle check --build $(BUILD)
	$(PYTHON) tests/cc/run.py --tools tests/cc/gnu --mode linux --build $(BUILD)
	TC_GNU_O=2 $(PYTHON) tests/cc/run.py --tools tests/cc/gnu --mode linux --build $(BUILD)
# 11/30/26 (stage 2): the corpus through the toolchain itself, its four stages as host tools, and the mixing test
# in the other three pairings of the two compilers (run.py --pairing; the corpus's own run is the fourth, GCC's file
# by GCC and the other by cc). Then the bootstrap in linux mode (tests/cc/bootstrap.py): cc as GCC built it compiles
# the toolchain's sources into a second cc on the shim, that one a third, that one a fourth, each the same bytes as
# the one before; once against the shim's libraries as GCC made them, once with crt0.o, libsurf.a and libcc.a made
# by the first cc as well, so that the second cc has no object of GCC's in it.
unittest-tc-rt-corpus: unittest-tc-rt-own
.PHONY: unittest-tc-rt-own
unittest-tc-rt-own: $(addprefix $(BUILD)/host/tc/,cc cpp cc1 as ld ar) $(TC_LINUXRT)/selftest $(TC_LINUXRT_LIBS)
	$(PYTHON) tests/cc/run.py --tools $(BUILD)/host/tc --mode linux --build $(BUILD)
	$(PYTHON) tests/cc/run.py --tools $(BUILD)/host/tc --mode linux --build $(BUILD) --pairing swapped mixed
	$(PYTHON) tests/cc/run.py --tools $(BUILD)/host/tc --mode linux --build $(BUILD) --pairing none mixed
	$(PYTHON) tests/cc/run.py --tools $(BUILD)/host/tc --mode linux --build $(BUILD) --pairing all mixed
	$(PYTHON) tests/cc/bootstrap.py --cc $(BUILD)/host/tc/cc --lib $(TC_LINUXRT) --work $(BUILD)/host/tc/bootstrap --rounds 4
	$(PYTHON) tests/cc/bootstrap.py --cc $(BUILD)/host/tc/cc --lib $(TC_LINUXRT) --work $(BUILD)/host/tc/bootstrap-own --rounds 4 \
		--ar $(BUILD)/host/tc/ar --libsurf "$(USER_LIB_SRC) $(USER_LIB_ASM:%=user/libsurf/%.S)" --libcc "$(TC_RT_SRC)"
else
unittest-tc-rt-corpus:
	@echo "unittest-tc-rt: the Linux shim and the corpus of tests/cc are skipped: this host cannot build and run i386 Linux programs (in Docker: devenv/build.sh unittest)"
endif
# after a new test: its expected output from GCC and glibc, written into tests/cc/corpus/ (in Docker, whose export
# has it: copy build/docker/tests/cc/corpus/NAME.expected into the tree)
tc-rt-expected: $(TC_LINUXRT_LIBS)
	$(PYTHON) tests/cc/run.py --oracle write --build $(BUILD)
test-tc-rt-surfos: $(KERNEL) images
	$(PYTHON) tests/cc/run.py --tools tests/cc/gnu --mode surfos --build $(BUILD) --qemu $(QEMU) --initrd $(INITRD) --disk $(DISKIMG) \
		--lib $(IMAGES)/initrd/lib --include $(IMAGES)/initrd/include
# 11/30/26 (stage 2): the bootstrap on SurfOS itself, in QEMU: the initrd's cc compiles the toolchain's sources,
# from a FAT32 disk made for it, into a second cc, that one a third, and SurfOS's cmp says whether the two are the
# same bytes; each round timed, with the memory its largest compile and its link needed (tests/cc/bootstrap_surfos.py).
# A boot of some minutes: not part of unittest or test-all.
.PHONY: test-tc-rt-bootstrap
test-tc-rt-bootstrap: $(KERNEL) images
	$(PYTHON) tests/cc/bootstrap_surfos.py --kernel $(KERNEL) --initrd $(INITRD) --qemu $(QEMU) --work $(BUILD)/host/tc/bootstrap-surfos
# 11/30/26 (stage 2): the TC=surf switch's own test: without TC, make's commands are the same with and without the
# switch's blocks; other values are refused; a TC=surf tree's folders are its own (tests/cc/test_tcsurf.py)
unittest-tc-rt: unittest-tc-rt-switch
.PHONY: unittest-tc-rt-switch
unittest-tc-rt-switch:
	MAKE_FOR_TEST="$(firstword $(MAKE))" $(PYTHON) tests/cc/test_tcsurf.py

# 11/22/26 (the C toolchain, track ld): ld, ar and nm as host tools at $(BUILD)/host/tc/, the same sources and mains
# as the programs' (-DTC_HOST: ldio.c writes a file with POSIX's calls there, since saveutil.h reads SurfOS's stat),
# in strict C99 so that the toolchain's own compiler will take them. test_ld drives the libraries from memory against
# the objects, archives and GNU-linked programs kept in tests/host/ld/fix/ (tests/host/ld/mkfix.sh makes them in the
# build's Docker image); oracle.py holds the three tools to those files too, and where GNU's binutils for the i386 are
# installed (the image; not the Mac) to GNU's ld, ar and nm themselves, both ways. The sanitizer and fuzzing runs are
# the Mac's (test_ld.c's header).
TCLD_HOST_FLAGS = $(HOSTFLAGS) -std=c99 -pedantic -Wextra -D_POSIX_C_SOURCE=200809L -DTC_HOST -Iuser/bin
TCLD_HOST_LIB   = $(addprefix user/cc/ld/,link.c output.c elfread.c archive.c) user/cc/tcbuf.c
TCLD_HOST_HDRS  = $(wildcard user/cc/ld/*.h) user/cc/tc.h
$(BUILD)/host/tc/ld: user/cc/ld/ldmain.c user/cc/ld/ldio.c $(TCLD_HOST_LIB) user/cc/tcfile.c $(TCLD_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCLD_HOST_FLAGS) $(filter %.c,$^) -o $@
$(BUILD)/host/tc/ar: user/cc/ld/armain.c user/cc/ld/ldio.c user/cc/ld/archive.c user/cc/ld/elfread.c user/cc/tcbuf.c \
                     user/cc/tcfile.c $(TCLD_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCLD_HOST_FLAGS) $(filter %.c,$^) -o $@
$(BUILD)/host/tc/nm: user/cc/ld/nmmain.c user/cc/ld/nmlist.c user/cc/ld/ldio.c user/cc/ld/archive.c user/cc/ld/elfread.c \
                     user/cc/tcbuf.c user/cc/tcfile.c $(TCLD_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCLD_HOST_FLAGS) $(filter %.c,$^) -o $@
$(BUILD)/host/test_ld: tests/host/test_ld.c $(TCLD_HOST_LIB) user/cc/ld/nmlist.c user/cc/tcfile.c $(TCLD_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCLD_HOST_FLAGS) -Iuser/cc/ld $(filter %.c,$^) -o $@
unittest: unittest-tc-ld
.PHONY: unittest-tc-ld
unittest-tc-ld: $(BUILD)/host/test_ld $(BUILD)/host/tc/ld $(BUILD)/host/tc/ar $(BUILD)/host/tc/nm
	$(BUILD)/host/test_ld
	$(PYTHON) tests/host/ld/oracle.py --tools $(BUILD)/host/tc
# TC_LD=1: every user program is linked by $(BUILD)/host/tc/ld instead of GNU's ld (tests/host/ld/tcld.py stands in
# for $(LD) and takes "-T user/user.ld" out: that layout is built into the linker), so that the smoke test runs from
# an initrd SurfOS's own linker made. TC_LD=check: and each program is held against GNU's link of the same objects,
# byte for byte (tcld.py --check). Any other value is refused, 0 too. Without TC_LD nothing here changes the build.
# With it the programs depend on the linker and on tcld.py as on their objects, so a changed linker links them again.
# How they were linked last is written in a file beside them (tc-ld, tc-ld-check or gnu-ld). When this build links
# them another way, in any direction (GNU's to SurfOS's, back, and from 1 to check, which must run the comparison
# and not find the programs done), every program is linked again, and no file's time decides that: the programs
# then depend on FORCE, and the file's rule removes them before it writes the new word, so that a build stopped
# half-way finds the ones it had not reached missing. (Had the programs only depended on the file, a file system
# or a make that keeps whole seconds would have found a program linked in the second the word was written up to
# date, and for good.) When it is the same way nothing here has a rule, so make -n says what make would do. The
# file is read while make reads this (cat) and written, like the programs removed, only by its rule: make -n
# deletes and writes nothing. A tree in which TC_LD was never used has no such file, and its default build has no
# rule for one.
# These lines must stand below the last "USER_PROGS +=": $(USER_BINS) is read here, as it is so far. The linker is
# set for every file of $(BUILD)/user/bin whatever comes later, and a program this block had not seen stops the
# build with its name instead of being linked without its dependencies here (or, as it was, by GNU's ld silently).
TCLD_STAMP = $(BUILD)/user/bin/.linked-by-tc-ld
TCLD_BINS := $(USER_BINS)
ifneq ($(filter-out 1 check,$(TC_LD)),)
$(error TC_LD=$(TC_LD): only TC_LD=1 (the user programs linked by SurfOS's own ld) and TC_LD=check (and each held against GNU's link))
endif
ifneq ($(TC_LD),)
TCLD_BY = tc-ld$(if $(filter check,$(TC_LD)),-check)
TCLD_LATE = $(error $@ joined USER_PROGS below the TC_LD lines of the Makefile: move the lines below it, so that it depends on the linker too)
$(BUILD)/user/bin/%: LD = $(if $(filter $@,$(TCLD_BINS)),,$(TCLD_LATE))$(PYTHON) tests/host/ld/tcld.py $(if $(filter check,$(TC_LD)),--check) $(BUILD)/host/tc/ld --
$(TCLD_BINS): $(BUILD)/host/tc/ld tests/host/ld/tcld.py tests/host/ld/elfcmp.py $(TCLD_STAMP)
else
TCLD_BY = gnu-ld
ifneq ($(wildcard $(TCLD_STAMP)),)
$(TCLD_BINS): $(TCLD_STAMP)
endif
endif
TCLD_WAS := $(shell cat $(TCLD_STAMP) 2>/dev/null)
ifneq ($(TC_LD)$(wildcard $(TCLD_STAMP)),)
ifneq ($(TCLD_WAS),$(TCLD_BY))
$(TCLD_BINS): FORCE
$(TCLD_STAMP): FORCE
	@mkdir -p $(dir $@)
	@rm -f $(TCLD_BINS)
	@echo "$(TCLD_BY)" > $@
endif
endif
# (the end of TC_LD's block: tests/host/ld/oracle.py runs these lines in a makefile of its own)

# 11/22/26 (the C toolchain, track as)
# The assembler on the host. $(BUILD)/host/tc/as is SurfOS's as from the same source and the same main (TC_HOST picks
# only the host's way of replacing a file): the toolchain's harness and the other tracks' tests find it there.
# test_as drives as_run() from memory: GNU as's bytes for the corpus are kept in tests/host/as/, so it checks them on
# a Mac too. oracle.py runs GNU as, objdump and readelf themselves on the corpus and on GCC's output of user/bin
# where they exist (the devenv's Docker image), and says that it skips where they do not. No sanitizers here (a
# 32-bit sanitizer binary hangs in the Docker image): test_as.c's header says how to run them on the Mac.
# make tc-as-fixtures writes the corpus and GNU's dumps afresh into $(BUILD)/tc-as-fixtures, to copy over
# tests/host/as/ after a change to gen.py or to the corpus.
$(BUILD)/host/tc/as: $(TC_AS_SRC) user/cc/tcbuf.c user/cc/tcfile.c user/cc/tc.h user/cc/as/as.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -DTC_HOST $(TC_AS_SRC) user/cc/tcbuf.c user/cc/tcfile.c -o $@
$(BUILD)/host/test_as: tests/host/test_as.c $(TC_AS_LIB) user/cc/tc.h user/cc/as/as.h
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/cc -Iuser/cc/as tests/host/test_as.c $(TC_AS_LIB) -o $@
unittest: unittest-tc-as
.PHONY: unittest-tc-as tc-as-fixtures
unittest-tc-as: $(BUILD)/host/test_as $(BUILD)/host/tc/as
	$(BUILD)/host/test_as
	$(PYTHON) tests/host/as/oracle.py --as $(BUILD)/host/tc/as --test $(BUILD)/host/test_as
tc-as-fixtures: $(BUILD)/host/test_as $(BUILD)/host/tc/as
	$(PYTHON) tests/host/as/oracle.py --as $(BUILD)/host/tc/as --test $(BUILD)/host/test_as --update $(BUILD)/tc-as-fixtures

# 11/22/26 (the C toolchain, track cpp): the preprocessor on the host. $(BUILD)/host/tc/cpp is the program as it is,
# where the other stages' tests and the harness look for it (its saveutil.h through the command-line tools' shim,
# tests/host/cli/cli_host.h, and so not at -m32). test_cpp links the library and drives it from memory: tables of
# sources, the standard's examples, #if's arithmetic, every message and limit, every allocation refused in turn,
# damaged text; it is built as strict C99, which is all the toolchain's own compiler will take. tool.py runs the
# program for what its main adds (options, standard input, -o, the statuses). oracle.py puts every
# .c and .h under user/ through the tool and through gcc -E -P and compares token for token (it says so and passes
# where there is no GCC). Sanitizer runs are the Mac's: test_cpp.c's header says how.
# 11/22/26 (the review's round): oracle.py also holds the tool to tests/host/cpp/kept/, hard sources with what GCC made
# of each kept beside it, with or without a GCC; where there is one, the kept text is held to it too.
# 11/25/26 (the second round): puzzles.py makes 772 programs of macros that name themselves and each other and holds
# the tool to what clang made of each (kept/puzzles.clang; with a clang, the kept text is held to it too); asm.py puts
# libsurf's .S files and kept/mixed.S through -x assembler-with-cpp and assembles what comes out; cpp_write0 is the
# program built so that a write to a file writes nothing (tests/host/cpp/write0.h), for tool.py to see what it says.
# 11/26/26 (the third round): puzzles.py makes two kinds of program more (lists whose parentheses do not match, strings
# of calls with empty arguments), and asm.py takes every .S of tests/host/cpp/kept/: stmt_*.S are statements written
# on several lines, and macros with the assembler's own # and ##.
TCCPP_HOST_SRC = $(TCCPP_LIB_SRC) user/cc/tcbuf.c
TCCPP_HOST_DEP = $(TCCPP_HOST_SRC) user/cc/cpp/cpp.h user/cc/tc.h
$(BUILD)/host/tc/cpp: user/cc/cpp/main.c user/cc/tcfile.c $(TCCPP_HOST_DEP) user/bin/saveutil.h tests/host/cli/cli_host.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $@"
	$(Q)$(HOSTCC) $(filter-out -m32,$(HOSTFLAGS)) -include tests/host/cli/cli_host.h -Itests/host/cli \
	    user/cc/cpp/main.c user/cc/tcfile.c $(TCCPP_HOST_SRC) -o $@
$(BUILD)/host/test_cpp: tests/host/test_cpp.c $(TCCPP_HOST_DEP)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -std=c99 -pedantic-errors -Wextra -Iuser/cc tests/host/test_cpp.c $(TCCPP_HOST_SRC) -o $@
unittest: unittest-tc-cpp
.PHONY: unittest-tc-cpp
$(BUILD)/host/cpp_write0: user/cc/cpp/main.c user/cc/tcfile.c $(TCCPP_HOST_DEP) user/bin/saveutil.h tests/host/cli/cli_host.h tests/host/cpp/write0.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $@"
	$(Q)$(HOSTCC) $(filter-out -m32,$(HOSTFLAGS)) -include tests/host/cli/cli_host.h -include tests/host/cpp/write0.h \
	    -Itests/host/cli user/cc/cpp/main.c user/cc/tcfile.c $(TCCPP_HOST_SRC) -o $@
unittest-tc-cpp: $(BUILD)/host/test_cpp $(BUILD)/host/tc/cpp $(BUILD)/host/cpp_write0
	$(BUILD)/host/test_cpp
	$(PYTHON) tests/host/cpp/tool.py $(BUILD)/host/tc/cpp $(BUILD)/host/cpp_write0
	$(PYTHON) tests/host/cpp/puzzles.py $(BUILD)/host/tc/cpp
	$(PYTHON) tests/host/cpp/asm.py $(BUILD)/host/tc/cpp
	$(PYTHON) tests/host/cpp/oracle.py $(BUILD)/host/tc/cpp

# 11/22/26 (the C toolchain, track cc1): the compiler proper, user/cc/cc1/, a library with cc1_run() (user/cc/tc.h) and a
# small main for the host tool $(BUILD)/host/tc/cc1 [-o out.s] in.i; on SurfOS the stage is inside cc. tests/host/test_cc1.c
# drives the library from memory everywhere: floating constants, the parser and type checker, kept assembly
# (tests/host/cc1/expect, digests.txt), refused allocations, limits, damaged input. Where the host runs i386 programs (the
# devenv's Docker image; not the Mac) tests/host/cc1/oracle.sh runs the corpus tests/host/cc1/run against GCC's output, the
# mixing test of the two compilers' objects in all four pairings, libsurf's, bc's and awk's own host tests on objects cc1
# made, cc1 compiled by itself, and programs tests/host/cc1/gen.py writes by seed (initialisers, bit-field layouts,
# integers compared with floating values, prototypes with old-style definitions, declarations inside blocks, a very
# large function). GCC is the reference as -std=c99: floating evaluation is FLT_EVAL_METHOD 2 on both sides.
# No sanitizer build here: test_cc1.c's header says how to run them on the Mac.
TC_CC1_LIB  = $(filter-out user/cc/cc1/main.c,$(wildcard user/cc/cc1/*.c)) user/cc/tcbuf.c user/cc/tcfile.c
TC_CC1_HDR  = user/cc/tc.h user/cc/cc1/cc1.h
$(BUILD)/host/tc/cc1: user/cc/cc1/main.c $(TC_CC1_LIB) $(TC_CC1_HDR)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -std=c99 -Wextra -Iuser/cc user/cc/cc1/main.c $(TC_CC1_LIB) -o $@
$(BUILD)/host/test_cc1: tests/host/test_cc1.c $(TC_CC1_LIB) $(TC_CC1_HDR)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -std=c99 -Wextra -Iuser/cc tests/host/test_cc1.c $(TC_CC1_LIB) -o $@
unittest: unittest-tc-cc1
.PHONY: unittest-tc-cc1
unittest-tc-cc1: $(BUILD)/host/test_cc1 $(BUILD)/host/tc/cc1
	$(BUILD)/host/test_cc1 tests/host/cc1
ifneq ($(HOST32),)
	HOSTCC="$(HOSTCC)" PYTHON="$(PYTHON)" sh tests/host/cc1/oracle.sh $(BUILD)/host/tc/cc1 $(BUILD)/host/tc/cc1-oracle
else
	@echo "cc1: the execution oracle, the mixing test and the self-compilation are skipped: this host does not run i386 programs"
endif

# 11/22/26 (the C toolchain, track make): make as a host tool, $(BUILD)/host/tc/make (the same source and main; a recipe
# runs through the host's sh there), and its tests. test_make runs everything but main.c against a world of its own
# (SurfOS's rule for times, the wait for the clock, what is refused, the limits, every allocation refused in turn) and
# damages the makefiles of the corpus, tests/host/make/; tests/test_make.py runs the host tool against GNU make on that
# corpus, process against process (4.3 in the devenv; with no GNU make on PATH it says so and passes). No sanitizer
# build here: test_make.c's header says how to run them on the Mac. -D_FILE_OFFSET_BITS=64: at -m32 a folder of the
# devenv's volume cannot be read otherwise (its file numbers do not fit 32 bits, and readdir() gives up).
MK_HOST_SRC = $(filter-out user/make/main.c,$(wildcard user/make/*.c))
$(BUILD)/host/tc/make: $(wildcard user/make/*.c) user/make/mk.h user/cc/tc.h user/cc/tcbuf.c user/cc/tcfile.c
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -DMK_HOST_POSIX -D_FILE_OFFSET_BITS=64 -Iuser/cc -Iuser/make $(filter %.c,$^) -o $@
$(BUILD)/host/test_make: tests/host/test_make.c $(MK_HOST_SRC) user/make/mk.h user/cc/tc.h user/cc/tcbuf.c
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -D_FILE_OFFSET_BITS=64 -Iuser/cc -Iuser/make $(filter %.c,$^) -o $@
unittest: unittest-tc-make
.PHONY: unittest-tc-make
unittest-tc-make: $(BUILD)/host/test_make $(BUILD)/host/tc/make
	$(BUILD)/host/test_make tests/host/make
	$(PYTHON) tests/test_make.py $(BUILD)/host/tc/make

# 11/22/26 (the C toolchain, track driver): cc on the host. $(BUILD)/host/tc/cc is the program from the same source and
# the same main (TC_HOST: a file is replaced with the host's own calls, since saveutil.h reads SurfOS's struct stat),
# with all four stages in it: a cross compiler, which the harness of tests/cc and the later tracks find there.
# test_driver runs cc_run() from memory with the real stages against a table of files: every mode, the endings, the
# options, the statuses, what a failed build leaves, every allocation refused in turn. tests/host/driver/tool.py runs
# the program for what its main adds (files really replaced, SURFCC_INCLUDE and SURFCC_LIB, nothing left beside an
# output). Both run on the Mac too. Where the host runs i386 programs (the devenv's Docker image),
# tests/host/driver/corpus.py builds every test of tests/cc/corpus with one command each (cc file... -o program: the
# four stages in one process, in memory), against libsurf on the Linux shim, runs it and holds its output to the
# corpus's; known.txt beside it names the tests that fail today for a fault in a stage, each with its reason, and a
# test named there that passes is said. make test-tc-driver-corpus puts the corpus through tests/cc/run.py itself,
# stage by stage, twice: with the four stages as programs ($(BUILD)/host/tc), and with cc behind the four names
# (tests/host/driver/tools); it is a report, not a part of unittest. No sanitizer build here: test_driver.c's header
# says how to run them on the Mac.
TCCC_HOST_FLAGS = $(HOSTFLAGS) -std=c99 -pedantic -Wextra -D_POSIX_C_SOURCE=200809L -DTC_HOST -Iuser/cc
TCCC_HOST_LIB   = $(addprefix user/cc/,$(TCCC_STAGES)) user/cc/tcbuf.c
TCCC_HOST_HDRS  = user/cc/tc.h user/cc/driver/cc.h $(wildcard user/cc/cpp/*.h user/cc/cc1/*.h user/cc/as/*.h user/cc/ld/*.h)
TCCC_I386      := $(if $(HOST32),$(shell uname -sm | grep -Eq '^Linux (x86_64|i[3-6]86)$$' && echo yes))
TCCC_SHIM       = $(addprefix $(BUILD)/host/tc/linuxrt/,crt0.o libsurf.a libcc.a)
$(BUILD)/host/tc/cc: user/cc/driver/main.c user/cc/driver/driver.c user/cc/tcfile.c $(TCCC_HOST_LIB) $(TCCC_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCCC_HOST_FLAGS) $(filter %.c,$^) -o $@
$(BUILD)/host/test_driver: tests/host/test_driver.c user/cc/driver/driver.c $(TCCC_HOST_LIB) $(TCCC_HOST_HDRS)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(TCCC_HOST_FLAGS) -Iuser/cc/driver $(filter %.c,$^) -o $@
unittest: unittest-tc-driver
.PHONY: unittest-tc-driver test-tc-driver-corpus
unittest-tc-driver: $(BUILD)/host/test_driver $(BUILD)/host/tc/cc
	$(BUILD)/host/test_driver
	$(PYTHON) tests/host/driver/tool.py $(BUILD)/host/tc/cc
ifeq ($(TCCC_I386),yes)
unittest-tc-driver: unittest-tc-driver-corpus
.PHONY: unittest-tc-driver-corpus
unittest-tc-driver-corpus: $(BUILD)/host/tc/cc $(TCCC_SHIM)
	$(PYTHON) tests/host/driver/corpus.py --cc $(BUILD)/host/tc/cc --build $(BUILD) --known tests/host/driver/known.txt
test-tc-driver-corpus: $(addprefix $(BUILD)/host/tc/,cc cpp cc1 as ld) $(TCCC_SHIM)
	-$(PYTHON) tests/cc/run.py --tools $(BUILD)/host/tc --mode linux --build $(BUILD) --work $(BUILD)/host/tc/corpus-stages -v
	-TC_CC=$(abspath $(BUILD)/host/tc/cc) $(PYTHON) tests/cc/run.py --tools tests/host/driver/tools --mode linux \
	    --build $(BUILD) --work $(BUILD)/host/tc/corpus-cc -v
	-$(PYTHON) tests/host/driver/corpus.py --cc $(BUILD)/host/tc/cc --build $(BUILD) -v
else
unittest-tc-driver: unittest-tc-driver-corpus-skipped
.PHONY: unittest-tc-driver-corpus-skipped
unittest-tc-driver-corpus-skipped:
	@echo "unittest-tc-driver: the corpus through cc is skipped: this host cannot build and run i386 Linux programs (in Docker: devenv/build.sh unittest)"
test-tc-driver-corpus:
	@echo "test-tc-driver-corpus: skipped: this host cannot build and run i386 Linux programs (in Docker: devenv/build.sh test-tc-driver-corpus)"
endif

unittest: $(BUILD)/host/test_blibc $(BUILD)/host/test_bootinfo $(BUILD)/host/test_framebuffer $(BUILD)/host/test_usb \
          $(BUILD)/host/test_part $(BUILD)/host/test_libc $(BUILD)/host/test_mkfs $(BUILD)/host/test_prompt $(BUILD)/host/test_cp \
          $(BUILD)/host/test_cp437 $(BUILD)/host/test_pager $(BUILD)/host/test_telnet $(BUILD)/host/test_telnetd \
          $(BUILD)/host/test_pciinfo $(BUILD)/host/test_iwlfw $(BUILD)/host/test_httpd $(BUILD)/host/test_ftp \
          $(BUILD)/host/test_fetch $(BUILD)/host/test_wclock $(BUILD)/host/test_wcharmap \
          $(BUILD)/host/test_fatfs $(BUILD)/host/test_fatsave $(BUILD)/host/test_fatfuzz $(BUILD)/host/test_fatconc
	$(BUILD)/host/test_blibc
	$(BUILD)/host/test_bootinfo
	$(BUILD)/host/test_framebuffer
	$(BUILD)/host/test_usb
	$(BUILD)/host/test_part
	$(PYTHON) tests/test_part_tools.py $(BUILD)/host/test_part
	$(BUILD)/host/test_libc
	$(BUILD)/host/test_mkfs
	$(BUILD)/host/test_fatfs
	$(BUILD)/host/test_fatsave
	$(BUILD)/host/test_fatfuzz
	$(BUILD)/host/test_fatconc 11 3 3 1 30 0
	$(BUILD)/host/test_fatconc 12 3 4 1 0 1
	$(BUILD)/host/test_fatconc 21 3 3 1 100 1 1 1 1 16384 0
	$(BUILD)/host/test_fatconc 33 3 6 1 0 1 0 0 1 8192 0
	$(BUILD)/host/test_fatconc umount
	$(BUILD)/host/test_fatconc mutex
	$(BUILD)/host/test_prompt
	$(BUILD)/host/test_cp
	$(BUILD)/host/test_cp437
	$(BUILD)/host/test_pager
	$(BUILD)/host/test_telnet
	$(BUILD)/host/test_telnetd
	$(BUILD)/host/test_pciinfo
	$(BUILD)/host/test_iwlfw
	$(BUILD)/host/test_httpd
	$(BUILD)/host/test_ftp
	$(BUILD)/host/test_fetch
	$(BUILD)/host/test_wclock
	$(BUILD)/host/test_wcharmap
	$(PYTHON) -m unittest discover -s tests -p test_qemu_ports.py
	$(PYTHON) -m unittest discover -s tests -p test_devloop.py
	$(PYTHON) -m unittest discover -s tests -p test_stick.py
	$(PYTHON) -m unittest discover -s tests -p test_source_sync.py
	$(PYTHON) -m unittest discover -s tests -p test_devenv.py

# ---- Wi-Fi, track C (10/9/26): lib/crypto/ and the WPA2 supplicant, on the host ---------------
# The kernel builds lib/crypto/ and net/wlan/ through SRC_C; here they are built against the SurfOS
# headers like the other kernel objects. random.c's and wpa.c's headers reach console.h's 2004 inline
# declarations, hence -fgnu89-inline. `make unittest` runs these first.
CRYPTO_HOST_OBJ = $(patsubst %.c,$(BUILD)/host/kernel/%.o,$(wildcard lib/crypto/*.c))
$(CRYPTO_HOST_OBJ) $(BUILD)/host/test_crypto: HOSTKERN_FLAGS += -fgnu89-inline
# Only the host random object can replace individual hardware attempts.
$(BUILD)/host/kernel/lib/crypto/random.o: HOSTKERN_FLAGS += -DCRYPTO_RANDOM_TEST
$(BUILD)/host/test_crypto: HOSTKERN_FLAGS += -ffunction-sections -Wl,--gc-sections
# 10/17/26: the test and the objects by name, as test_dns has them: its .d file lists kernel/websvc.c (the test
# includes it), and $^ passed that to the compiler again at a rebuild (sys_resolve defined twice)
$(BUILD)/host/test_crypto: tests/host/test_crypto.c $(CRYPTO_HOST_OBJ) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) tests/host/test_crypto.c $(filter %.o,$^) -o $@

# the supplicant (net/wlan/wpa.c) against a simulated access point and a captured handshake; the test
# has its own crypto_random() (scripted nonces), so random.o stays out
WPA_HOST_OBJ = $(BUILD)/host/kernel/net/wlan/wpa.o
$(WPA_HOST_OBJ) $(BUILD)/host/test_wpa: HOSTKERN_FLAGS += -fgnu89-inline
$(BUILD)/host/test_wpa: tests/host/test_wpa.c $(WPA_HOST_OBJ) $(filter-out %/random.o,$(CRYPTO_HOST_OBJ)) $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@

test-wifi-c: $(BUILD)/host/test_crypto $(BUILD)/host/test_wpa
	$(BUILD)/host/test_crypto
	$(BUILD)/host/test_wpa

unittest: test-wifi-c
.PHONY: test-wifi-c
-include $(wildcard $(BUILD)/host/kernel/lib/crypto/*.d $(BUILD)/host/kernel/net/wlan/wpa.d)

# 10/9/26 (Wi-Fi, track S): the station layer's pure parts on the host: the 802.11 frames (net/wlan/ieee80211.c).
# net/wlan.h reaches console.h's 2004 inline declarations, as fs/vfs.h does for test_mkfs.
WLAN_HOSTTESTS = $(BUILD)/host/test_ieee80211
$(WLAN_HOSTTESTS) $(BUILD)/host/kernel/net/wlan/ieee80211.o: HOSTKERN_FLAGS += -fgnu89-inline
$(BUILD)/host/test_ieee80211: tests/host/test_ieee80211.c $(BUILD)/host/kernel/net/wlan/ieee80211.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
unittest: unittest-wlan
unittest-wlan: $(WLAN_HOSTTESTS)
	$(BUILD)/host/test_ieee80211
-include $(wildcard $(BUILD)/host/kernel/net/wlan/*.d)
.PHONY: unittest-wlan

# 10/17/26 (the network manager): the text of the settings files on the stick (net/netcfg.c): settings.conf read and
# edited in place, networks.conf written and read back, SSIDs quoted, the DHCP lease timers
$(BUILD)/host/test_netcfg: tests/host/test_netcfg.c $(BUILD)/host/kernel/net/netcfg.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
unittest: unittest-netcfg
unittest-netcfg: $(BUILD)/host/test_netcfg
	$(BUILD)/host/test_netcfg
.PHONY: unittest-netcfg

# 10/25/26 (the network tools): multicast DNS messages (net/mdns_wire.c): queries answered to the group, QU and
# one-shot ones, known answers, probes, announcements, conflicts, broken messages, the names
$(BUILD)/host/test_mdns: tests/host/test_mdns.c $(BUILD)/host/kernel/net/mdns_wire.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -fgnu89-inline $^ -o $@
unittest: unittest-mdns
unittest-mdns: $(BUILD)/host/test_mdns
	$(BUILD)/host/test_mdns
.PHONY: unittest-mdns

clean:
	rm -rf build

help:
	@sed -n '2,18p' Makefile

.PHONY: all run run-vga test test-all test-tcp unittest debug iso run-iso images user clean help usb-image test-usb test-mkusb
-include $(DEPS) $(wildcard $(BUILD)/host/*.d $(BUILD)/host/kernel/*/*.d $(BUILD)/host/libsurf/*.d $(BUILD)/host/pager/*/*.d \
                           $(BUILD)/host/sim/*.d $(BUILD)/host/fatfs/fs/*.d $(BUILD)/host/fatconc/fs/*.d \
                           $(BUILD)/host/pager/tests/host/*.d)

# Undertow (10/10/26): bounded DNS packet decoding, constructed packets on the host.
$(BUILD)/host/test_dns: tests/host/test_dns.c $(BUILD)/host/kernel/net/dns_wire.o $(HOSTLIB_OBJ)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -fgnu89-inline -ffunction-sections -Wl,--gc-sections tests/host/test_dns.c $(filter %.o,$^) -o $@

$(BUILD)/host/test_dns: net/dns.c kernel/websvc.c

test-dns: $(BUILD)/host/test_dns
	$(BUILD)/host/test_dns
unittest: test-dns
.PHONY: test-dns

# Strict entropy checks retain QEMU's default CPU for the unsupported baseline;
# tools/qemu-run.py selects RDRAND explicitly only in the positive child guest.
test-entropy: $(KERNEL) $(INITRD)
	$(PYTHON) tools/qemu-run.py --qemu $(QEMU) --kernel $(KERNEL) --initrd $(INITRD) --entropy-test
.PHONY: test-entropy

# Undertow's host tests (10/10/26). Its modules are built with the host's C library, -m32 as
# HOSTFLAGS has it; tests/host/undertow/surf.h stands in for SurfOS's own calls, which each test
# defines, and tests/host/undertow/alloc.c for malloc and its friends, so that a test can count
# what a module holds and make any allocation fail. Every test also builds the real program,
# so the modules compile against SurfOS's own headers (user/include) as well.
UT_HOSTFLAGS = $(HOSTFLAGS) -Itests/host/undertow -Iuser/undertow -MMD -MP
UT_ALLOC     = -Dmalloc=ut_test_malloc -Dcalloc=ut_test_calloc -Drealloc=ut_test_realloc -Dfree=ut_test_free \
               -Dstrdup=ut_test_strdup -Dstrndup=ut_test_strndup
$(BUILD)/host/undertow/%.o: user/undertow/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $(UT_ALLOC) -c $< -o $@

$(BUILD)/host/undertow/alloc.o: tests/host/undertow/alloc.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) -c $< -o $@
-include $(wildcard $(BUILD)/host/undertow/*.d)

# url.c (task 3)
$(BUILD)/host/test_undertow_url: tests/host/test_undertow_url.c $(BUILD)/host/undertow/url.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Iuser/undertow tests/host/test_undertow_url.c $(BUILD)/host/undertow/url.o -o $@

test-undertow-url: $(BUILD)/host/test_undertow_url $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_url
unittest: test-undertow-url
.PHONY: test-undertow-url

# util.c and config.c (the shared helpers, the settings and the clock)
$(BUILD)/host/test_undertow_util: tests/host/test_undertow_util.c $(BUILD)/host/undertow/util.o \
                                  $(BUILD)/host/undertow/config.o $(BUILD)/host/undertow/alloc.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-util: $(BUILD)/host/test_undertow_util $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_util
unittest: test-undertow-util
.PHONY: test-undertow-util

# -- http.c (track H) --
# http.c against scripted servers: the test provides the transport's calls itself, so neither
# transport.o nor TLS is linked; url.c resolves the redirects as it does in the program.
$(BUILD)/host/test_undertow_http: tests/host/test_undertow_http.c $(BUILD)/host/undertow/http.o \
                                  $(BUILD)/host/undertow/url.o $(BUILD)/host/undertow/util.o \
                                  $(BUILD)/host/undertow/alloc.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-http: $(BUILD)/host/test_undertow_http $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_http
unittest: test-undertow-http
.PHONY: test-undertow-http

# -- html.c (track R) --
# html.c (and html_scan.c, its tokenizer's parts, 10/25/26) with url.c and util.c: the fixtures in tests/fixtures/undertow/ (NAME.html, or NAME.body for other text,
# in; NAME.txt and NAME.doc what must come out) and pages the test makes. The test brings its own allocator, which counts bytes so that a
# document's bytes field is checked, so alloc.o is not linked.
$(BUILD)/host/test_undertow_html: tests/host/test_undertow_html.c $(BUILD)/host/undertow/html.o \
                                  $(BUILD)/host/undertow/html_scan.o \
                                  $(BUILD)/host/undertow/url.o $(BUILD)/host/undertow/util.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-html: $(BUILD)/host/test_undertow_html $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_html tests/fixtures/undertow
unittest: test-undertow-html
.PHONY: test-undertow-html

# The same test with UndefinedBehaviorSanitizer at SurfOS's ABI (-m32, where a long is 32 bits), when the host
# compiler has it for that ABI (gcc with lib32ubsan): arithmetic that overflows only in 32 bits stops the test.
UT_UBSAN      := $(shell echo 'int main(void){return 0;}' | $(HOSTCC) $(HOST32) -fsanitize=undefined -x c - -o /dev/null 2>/dev/null && echo yes)
UT_UBSANFLAGS  = $(HOSTFLAGS) -fsanitize=undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer \
                 -Itests/host/undertow -Iuser/undertow
$(BUILD)/host/undertow-ubsan/%.o: user/undertow/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (UBSan)"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) -MMD -MP $(UT_ALLOC) -c $< -o $@

$(BUILD)/host/test_undertow_html_ubsan: tests/host/test_undertow_html.c $(BUILD)/host/undertow-ubsan/html.o \
                                        $(BUILD)/host/undertow-ubsan/html_scan.o \
                                        $(BUILD)/host/undertow-ubsan/url.o $(BUILD)/host/undertow-ubsan/util.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) $^ -o $@

test-undertow-html-ubsan: $(if $(UT_UBSAN),$(BUILD)/host/test_undertow_html_ubsan)
	$(if $(UT_UBSAN),$(BUILD)/host/test_undertow_html_ubsan tests/fixtures/undertow,@echo "test-undertow-html-ubsan: skipped: $(HOSTCC) has no UndefinedBehaviorSanitizer for $(or $(HOST32),this ABI)")
unittest: test-undertow-html-ubsan
.PHONY: test-undertow-html-ubsan
-include $(wildcard $(BUILD)/host/undertow-ubsan/*.d)

# -- wundertow, the browser's window (10/25/26) --
# doc.c with html_scan.c, url.c, util.c and the test's allocator: the fixtures in tests/fixtures/wundertow/ (NAME.html
# in, NAME.tree out) and Undertow's own pages; layout.c and paint.c with the console's font and code page 437 (built
# for the host as the kernel's): NAME.layout, pages made there and every page at widths from 64 to 1300 pixels;
# browser.c driven as a person drives the window. Each test also builds the real program.
WT_HOSTFLAGS = $(UT_HOSTFLAGS) -Iuser/wundertow -idirafter user/include
WT_HOST_UT   = $(addprefix $(BUILD)/host/undertow/,html_scan.o url.o util.o alloc.o)
WT_HOST_DRAW = $(addprefix $(BUILD)/host/wundertow/,doc.o form.o font.o layout.o paint.o) $(BUILD)/host/kernel/driver/font8x16.o \
               $(BUILD)/host/kernel/driver/cp437.o
WT_HOST_DRAW += $(addprefix $(BUILD)/host/wundertow/,docstyle.o css.o fontmetrics.o)     # 11/01/26: a page's CSS
WT_HOST_DRAW += $(addprefix $(BUILD)/host/kernel/driver/,font12x24.o font16x32.o)    # and real sizes
$(BUILD)/host/wundertow/%.o: user/wundertow/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $(UT_ALLOC) -c $< -o $@
-include $(wildcard $(BUILD)/host/wundertow/*.d)

$(BUILD)/host/test_wundertow_doc: tests/host/test_wundertow_doc.c $(BUILD)/host/wundertow/doc.o $(BUILD)/host/wundertow/form.o $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

$(BUILD)/host/test_wundertow_doc: $(addprefix $(BUILD)/host/wundertow/,docstyle.o css.o)

test-wundertow-doc: $(BUILD)/host/test_wundertow_doc $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_doc tests/fixtures
unittest: test-wundertow-doc
.PHONY: test-wundertow-doc

$(BUILD)/host/test_wundertow_layout: tests/host/test_wundertow_layout.c $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-layout: $(BUILD)/host/test_wundertow_layout $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_layout tests/fixtures
unittest: test-wundertow-layout
.PHONY: test-wundertow-layout

$(BUILD)/host/test_wundertow_browser: tests/host/test_wundertow_browser.c $(addprefix $(BUILD)/host/wundertow/,browser.o find.o) \
                                      $(BUILD)/host/img/image_scale.o $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

$(BUILD)/host/test_wundertow_browser: $(BUILD)/host/wundertow/sheets.o

test-wundertow-browser: $(BUILD)/host/test_wundertow_browser $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_browser
unittest: test-wundertow-browser
.PHONY: test-wundertow-browser

# 11/1/26: forms: the model, what is sent to the byte, and the fields used as a person uses them
$(BUILD)/host/test_wundertow_form: tests/host/test_wundertow_form.c $(addprefix $(BUILD)/host/wundertow/,browser.o find.o sheets.o) \
                                   $(BUILD)/host/img/image_scale.o $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-form: $(BUILD)/host/test_wundertow_form $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_form
unittest: test-wundertow-form
.PHONY: test-wundertow-form

# 11/01/26 (Wundertow's milestone 3): the style sheet parser against sheets that are hostile, and the same test with
# UndefinedBehaviorSanitizer at SurfOS's ABI, as Undertow's HTML has it
$(BUILD)/host/test_wundertow_css: tests/host/test_wundertow_css.c $(BUILD)/host/wundertow/css.o \
                                  $(addprefix $(BUILD)/host/undertow/,util.o alloc.o)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-css: $(BUILD)/host/test_wundertow_css $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_css
unittest: test-wundertow-css
.PHONY: test-wundertow-css

# ... and the cascade, on pages made in the test
$(BUILD)/host/test_wundertow_style: tests/host/test_wundertow_style.c $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-style: $(BUILD)/host/test_wundertow_style $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_style
unittest: test-wundertow-style
.PHONY: test-wundertow-style

# ... and a page's sheets from the network, the browser driven as for its other tests
$(BUILD)/host/test_wundertow_sheets: tests/host/test_wundertow_sheets.c $(addprefix $(BUILD)/host/wundertow/,browser.o find.o sheets.o) \
                                     $(BUILD)/host/img/image_scale.o $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-sheets: $(BUILD)/host/test_wundertow_sheets $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_sheets
unittest: test-wundertow-sheets
.PHONY: test-wundertow-sheets

# 11/1/26: the loader, over real pipes to forked children that say what the test scripted (the test is loadproc.c)
$(BUILD)/host/test_wundertow_load: tests/host/test_wundertow_load.c \
                                   $(addprefix $(BUILD)/host/wundertow/,loader.o pump.o browser.o find.o sheets.o) \
                                   $(BUILD)/host/img/image_scale.o $(WT_HOST_DRAW) $(WT_HOST_UT)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -o $@

test-wundertow-load: $(BUILD)/host/test_wundertow_load $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_load
unittest: test-wundertow-load
.PHONY: test-wundertow-load

# 11/1/26: the picture decoders, on tests/fixtures/wundertow/images/ (tools/wundertow-images.py) and hostile files made
# in the test, and the same test with UndefinedBehaviorSanitizer at SurfOS's ABI, as Undertow's HTML has it: signed
# arithmetic that overflows only in 32 bits stops it (an unsigned size that wraps it does not see). AddressSanitizer
# hangs at -m32 under qemu-i386: tests/host/test_wundertow_image.c is run under it by hand, on the Mac
# 11/05/26 (track img): the decoders are libsurf's now (user/libsurf/image*.c, $(BUILD)/host/img/, above), with its
# inflate and CRC-32; the test is as it was
WT_IMAGE_NAMES = image.o image_bmp.o image_gif.o image_png.o image_jpeg.o image_scale.o inflate.o crc32.o
WT_HOST_IMAGE  = $(addprefix $(BUILD)/host/img/,$(WT_IMAGE_NAMES))
$(BUILD)/host/test_wundertow_image: tests/host/test_wundertow_image.c $(WT_HOST_IMAGE) \
                                    $(addprefix $(BUILD)/host/undertow/,util.o alloc.o)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(WT_HOSTFLAGS) $^ -lm -o $@

test-wundertow-image: $(BUILD)/host/test_wundertow_image $(BUILD)/user/bin/wundertow
	$(BUILD)/host/test_wundertow_image tests/fixtures
unittest: test-wundertow-image
.PHONY: test-wundertow-image

$(BUILD)/host/wundertow-ubsan/%.o: user/wundertow/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (UBSan)"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) -Iuser/wundertow -idirafter user/include -MMD -MP $(UT_ALLOC) -c $< -o $@

$(BUILD)/host/test_wundertow_css_ubsan: tests/host/test_wundertow_css.c $(BUILD)/host/wundertow-ubsan/css.o \
                                        $(BUILD)/host/undertow-ubsan/util.o $(BUILD)/host/undertow/alloc.o
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) -Iuser/wundertow -idirafter user/include $^ -o $@

test-wundertow-css-ubsan: $(if $(UT_UBSAN),$(BUILD)/host/test_wundertow_css_ubsan)
	$(if $(UT_UBSAN),$(BUILD)/host/test_wundertow_css_ubsan,@echo "test-wundertow-css-ubsan: skipped: $(HOSTCC) has no UndefinedBehaviorSanitizer for $(or $(HOST32),this ABI)")
unittest: test-wundertow-css-ubsan
.PHONY: test-wundertow-css-ubsan
-include $(wildcard $(BUILD)/host/wundertow-ubsan/*.d)

$(BUILD)/host/img-ubsan/%.o: user/libsurf/%.c
	@mkdir -p $(dir $@)
	@echo "HOSTCC $< (UBSan)"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) -idirafter user/include -MMD -MP $(UT_ALLOC) -c $< -o $@
-include $(wildcard $(BUILD)/host/img-ubsan/*.d)

$(BUILD)/host/test_wundertow_image_ubsan: tests/host/test_wundertow_image.c $(addprefix $(BUILD)/host/img-ubsan/,$(WT_IMAGE_NAMES)) \
                                          $(BUILD)/host/undertow-ubsan/util.o $(BUILD)/host/undertow/alloc.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_UBSANFLAGS) -Iuser/wundertow -idirafter user/include $^ -lm -o $@

test-wundertow-image-ubsan: $(if $(UT_UBSAN),$(BUILD)/host/test_wundertow_image_ubsan)
	$(if $(UT_UBSAN),$(BUILD)/host/test_wundertow_image_ubsan tests/fixtures,@echo "test-wundertow-image-ubsan: skipped: $(HOSTCC) has no UndefinedBehaviorSanitizer for $(or $(HOST32),this ABI)")
unittest: test-wundertow-image-ubsan
.PHONY: test-wundertow-image-ubsan

# -- session.c, view.c, main.c (track S) --
# session.c with the test's own fake ut_fetch() and ut_render() (never http.o or html.o)
$(BUILD)/host/test_undertow_session: tests/host/test_undertow_session.c $(BUILD)/host/undertow/session.o \
                                     $(BUILD)/host/undertow/url.o $(BUILD)/host/undertow/util.o \
                                     $(BUILD)/host/undertow/config.o $(BUILD)/host/undertow/alloc.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-session: $(BUILD)/host/test_undertow_session $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_session
unittest: test-undertow-session
.PHONY: test-undertow-session

# view.c and edit.c with the test's own terminal (views written into memory, keys from a script), and the
# console's real code page 437 (driver/cp437.c, which libsurf builds as user/libsurf/cp437.c); view.c finds
# its surfos/cp437.h in user/include after the host's own headers
$(BUILD)/host/undertow/view.o: UT_HOSTFLAGS += -idirafter user/include
$(BUILD)/host/test_undertow_view: tests/host/test_undertow_view.c $(BUILD)/host/undertow/view.o \
                                  $(BUILD)/host/undertow/edit.o $(BUILD)/host/undertow/util.o $(BUILD)/host/undertow/alloc.o \
                                  $(BUILD)/host/kernel/driver/cp437.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-view: $(BUILD)/host/test_undertow_view $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_view
unittest: test-undertow-view
.PHONY: test-undertow-view

# command.c: what a line typed at the prompt asks for (main.c carries it out)
$(BUILD)/host/test_undertow_command: tests/host/test_undertow_command.c $(BUILD)/host/undertow/command.o
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $^ -o $@

test-undertow-command: $(BUILD)/host/test_undertow_command $(BUILD)/user/bin/undertow
	$(BUILD)/host/test_undertow_command
unittest: test-undertow-command
.PHONY: test-undertow-command

# -- transport.c and Mbed TLS (track T) --
# Undertow's HTTPS (10/11/26): Mbed TLS 3.6.7, pinned by SHA-256 in third_party/undertow-lock.json and never
# committed (third_party/README.md). tools/fetch-webdeps.py downloads the release archive (or takes the cached,
# checked copy), extracts include/, library/ and LICENSE into third_party/mbedtls/ and writes the stamp below;
# devenv/build.sh runs it on the Mac before the tree is copied into Docker, and this rule runs it wherever the stamp
# is missing or older than the lock (a clean Linux checkout, CI), so one make builds everything. The sources are
# listed, not found with $(wildcard) (nothing is there before the fetch): the files tls_config.h compiles to code;
# one it newly needs shows up as an undefined symbol at the link.
MBEDTLS_DIR    = third_party/mbedtls
MBEDTLS_STAMP  = $(MBEDTLS_DIR)/UNDERTOW-LOCK
MBEDTLS_SRC    = aes.c asn1parse.c asn1write.c base64.c bignum.c bignum_core.c chacha20.c chachapoly.c cipher.c \
                 cipher_wrap.c constant_time.c ctr_drbg.c ecdh.c ecdsa.c ecp.c ecp_curves.c entropy.c gcm.c hkdf.c md.c \
                 mps_reader.c oid.c pem.c pk.c pk_ecc.c pk_wrap.c pkparse.c platform.c platform_util.c poly1305.c \
                 psa_crypto.c psa_crypto_aead.c psa_crypto_cipher.c psa_crypto_client.c \
                 psa_crypto_driver_wrappers_no_static.c psa_crypto_ecp.c psa_crypto_hash.c psa_crypto_mac.c \
                 psa_crypto_random.c psa_crypto_rsa.c psa_crypto_slot_management.c psa_util.c rsa.c rsa_alt_helpers.c \
                 sha1.c sha256.c sha512.c ssl_ciphersuites.c ssl_client.c ssl_msg.c ssl_tls.c ssl_tls12_client.c \
                 ssl_tls13_client.c ssl_tls13_generic.c ssl_tls13_keys.c x509.c x509_crt.c
MBEDTLS_CONF   = -DMBEDTLS_CONFIG_FILE='"tls_config.h"' -I$(MBEDTLS_DIR)/include -Iuser/undertow
MBEDTLS_OBJ    = $(MBEDTLS_SRC:%.c=$(BUILD)/user/mbedtls/%.o)
MBEDTLS_LIB    = $(BUILD)/user/mbedtls/libmbedtls.a
# The library is built with -O2 at every level (debugging Mbed TLS is not what -O0 is for, and slow crypto makes
# handshakes under QEMU slower still) and without debug information (it would add megabytes to the initrd); the
# target's other flags stay. -fbuiltin undoes -ffreestanding's -fno-builtin here: Mbed TLS reads unaligned words
# through memcpy() and relies on the compiler to make that one instruction (library/alignment.h).
MBEDTLS_CFLAGS = $(filter-out -O% -g,$(USER_CFLAGS)) -O2 -g0 -fbuiltin -Werror=implicit-function-declaration $(MBEDTLS_CONF)
# the cross-compiler's own 32-bit helpers (64-bit division), never the host's C library
UT_LIBGCC     := $(shell $(CC) -m32 -print-libgcc-file-name 2>/dev/null)

$(MBEDTLS_STAMP): third_party/undertow-lock.json
	$(PYTHON) tools/fetch-webdeps.py

# A source exists once the stamp does; this rule only makes make fetch first when it does not. The rules name their
# files (static patterns), so that make never chains its built-in rules through them.
MBEDTLS_SOURCES = $(addprefix $(MBEDTLS_DIR)/library/,$(MBEDTLS_SRC) ssl_tls12_server.c ssl_tls13_server.c)
$(MBEDTLS_SOURCES): | $(MBEDTLS_STAMP)
	@test -f $@ || { echo "$@ is not in the extracted Mbed TLS: run tools/fetch-webdeps.py --check"; exit 1; }

$(filter-out $(BUILD)/user/mbedtls/ssl_tls13_keys.o,$(MBEDTLS_OBJ)): $(BUILD)/user/mbedtls/%.o: $(MBEDTLS_DIR)/library/%.c $(MBEDTLS_STAMP) user/undertow/tls_config.h \
                                           user/undertow/tls_platform.h
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(MBEDTLS_CFLAGS) -c $< -o $@

$(MBEDTLS_LIB): $(MBEDTLS_OBJ)
	@echo "AR   $@"
	$(Q)rm -f $@ && $(AR) rcs $@ $(MBEDTLS_OBJ)

# transport.c and tls_platform.c see Mbed TLS's headers; the program links the library and libgcc after its
# own objects (the link rule above takes them from UNDERTOW_OBJ) and before libsurf, which both use
$(BUILD)/user/undertow/transport.o $(BUILD)/user/undertow/tls_platform.o: USER_CFLAGS += $(MBEDTLS_CONF)
$(BUILD)/user/undertow/transport.o $(BUILD)/user/undertow/tls_platform.o: $(MBEDTLS_STAMP)
UNDERTOW_OBJ  += $(MBEDTLS_LIB) $(UT_LIBGCC)
$(BUILD)/user/bin/undertow: $(MBEDTLS_LIB)

# 10/25/26: fetch, its objects and Undertow's it uses, then Mbed TLS and libgcc, before libsurf (as undertow)
$(BUILD)/user/bin/fetch: $(FETCH_OBJ) $(FETCH_UT_OBJ) $(MBEDTLS_LIB) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(FETCH_OBJ) $(FETCH_UT_OBJ) \
		$(MBEDTLS_LIB) $(UT_LIBGCC) $(USER_LIB)
# 11/05/26 (the desktop applications, track chat): wchat links Mbed TLS as fetch does (its rule is by its USER_PROGS line)
$(BUILD)/user/bin/wchat: $(MBEDTLS_LIB)

# 10/25/26 (track A, A9): sha256sum sees Mbed TLS's headers and links its SHA-256 and libgcc before libsurf (as fetch)
$(BUILD)/user/obj/sha256sum.o: USER_CFLAGS += $(MBEDTLS_CONF)
$(BUILD)/user/obj/sha256sum.o: $(MBEDTLS_STAMP)
$(BUILD)/user/bin/sha256sum: $(BUILD)/user/obj/sha256sum.o $(MBEDTLS_LIB) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $< $(MBEDTLS_LIB) $(UT_LIBGCC) \
		$(USER_LIB)

# 10/25/26: wundertow, its objects and Undertow's it uses, then Mbed TLS and libgcc, before libsurf (as fetch), whose
# font it draws with (10/26/26). 11/05/26 (the review of track img): libgcc again after libsurf, whose pictures it reads
# (image_scale.c divides in 64 bits), so that libsurf's needs are met whatever wundertow's own objects call
$(BUILD)/user/wundertow/%.o: user/wundertow/%.c
	@mkdir -p $(dir $@)
	@echo "UCC  $<"
	$(Q)$(CC) $(USER_CFLAGS) $(WUNDERTOW_CFLAGS) -c $< -o $@

$(BUILD)/user/bin/wundertow: $(WUNDERTOW_OBJ) $(WUNDERTOW_UT_OBJ) $(MBEDTLS_LIB) $(USER_CRT0) $(USER_LIB) user/user.ld
	@mkdir -p $(dir $@)
	@echo "ULD  $@"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o $@ $(USER_CRT0) $(WUNDERTOW_OBJ) $(WUNDERTOW_UT_OBJ) \
		$(MBEDTLS_LIB) $(UT_LIBGCC) $(USER_LIB) $(UT_LIBGCC)

# Every initrd checks the program first: a 32-bit i386 ELF with no undefined symbol (a weak reference would be 0 at
# run time). Until http.c calls the transport, --gc-sections leaves TLS out of undertow, so the same objects are also
# linked with the transport's entry points as roots (-u): undertow-tls.elf, never installed, is undertow with all of
# TLS in it, and gets the same checks. The file left says how much of each is Mbed TLS: the sizes of the symbols the
# library defines, out of all of them. 10/25/26: /bin/fetch, which calls the transport, gets the same checks.
UNDERTOW_LINKCHECK = $(BUILD)/user/undertow/link-check.txt
UNDERTOW_TLS_ELF   = $(BUILD)/user/undertow/undertow-tls.elf
UT_TRANSPORT_ROOTS = $(addprefix -u ,ut_transport_open ut_transport_read ut_transport_write ut_transport_close \
                       ut_transport_error ut_transport_verified ut_transport_tls ut_transport_cleanup ut_transport_status)
$(UNDERTOW_TLS_ELF): $(BUILD)/user/bin/undertow
	@echo "ULD  $@ (link check)"
	$(Q)$(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld $(UT_TRANSPORT_ROOTS) -o $@ $(USER_CRT0) \
		$(UNDERTOW_OBJ) $(USER_LIB)

define ut_link_check
u="$$($(NM) -u $(1))"; if [ -n "$$u" ]; then echo "$$u"; echo "$(1): undefined symbols"; exit 1; fi; \
readelf -h $(1) | grep -q 'Class:.*ELF32' && readelf -h $(1) | grep -q 'Machine:.*Intel 80386' \
	|| { echo "$(1): not a 32-bit i386 ELF"; exit 1; }; \
$(NM) -S -t d $(1) | awk 'FNR == NR { lib[$$1] = 1; next } NF == 4 { t += $$2; if($$4 in lib) m += $$2 } \
	END { printf "%s: %d bytes in symbols, %d of them Mbed TLS\n", "$(1)", t, m }' $@.lib - >> $@
endef

$(UNDERTOW_LINKCHECK): $(BUILD)/user/bin/undertow $(UNDERTOW_TLS_ELF) $(BUILD)/user/bin/fetch $(BUILD)/user/bin/wundertow \
                      $(MBEDTLS_LIB)
	@$(NM) $(MBEDTLS_LIB) | awk 'NF == 3 { print $$3 }' > $@.lib
	@rm -f $@
	@$(call ut_link_check,$(BUILD)/user/bin/undertow)
	@$(call ut_link_check,$(UNDERTOW_TLS_ELF))
	@$(call ut_link_check,$(BUILD)/user/bin/fetch)
	@$(call ut_link_check,$(BUILD)/user/bin/wundertow)
	@rm -f $@.lib
	@cat $@
$(INITRD) $(USB_INITRD): $(UNDERTOW_LINKCHECK)
-include $(MBEDTLS_OBJ:.o=.d)

# The host tests: the same configuration plus the server side for the test's peer (tests/host/undertow/
# tls_host_config.h), built apart from the target's and never linked into it
MBEDTLS_HOST_OBJ   = $(MBEDTLS_SRC:%.c=$(BUILD)/host/mbedtls/%.o) $(BUILD)/host/mbedtls/ssl_tls12_server.o \
                     $(BUILD)/host/mbedtls/ssl_tls13_server.o
MBEDTLS_HOST_LIB   = $(BUILD)/host/mbedtls/libmbedtls-host.a
MBEDTLS_HOST_CONF  = $(MBEDTLS_CONF) -DMBEDTLS_USER_CONFIG_FILE='"tls_host_config.h"' -Itests/host/undertow
$(filter-out $(BUILD)/host/mbedtls/ssl_tls13_keys.o,$(MBEDTLS_HOST_OBJ)): $(BUILD)/host/mbedtls/%.o: $(MBEDTLS_DIR)/library/%.c $(MBEDTLS_STAMP) user/undertow/tls_config.h \
                                                user/undertow/tls_platform.h tests/host/undertow/tls_host_config.h
	@mkdir -p $(dir $@)
	@echo "HOSTCC $<"
	$(Q)$(HOSTCC) $(HOSTFLAGS) -MMD -MP $(MBEDTLS_HOST_CONF) -c $< -o $@

$(MBEDTLS_HOST_LIB): $(MBEDTLS_HOST_OBJ)
	@echo "AR   $@"
	$(Q)rm -f $@ && $(AR) rcs $@ $(MBEDTLS_HOST_OBJ)
-include $(MBEDTLS_HOST_OBJ:.o=.d)

# transport.c and tls_platform.c on the host: their socket calls go to the test's simulated network (UT_HOST_NET,
# tests/host/undertow/surf.h)
$(BUILD)/host/undertow/transport.o $(BUILD)/host/undertow/tls_platform.o: UT_HOSTFLAGS += $(MBEDTLS_HOST_CONF) -DUT_HOST_NET
$(BUILD)/host/undertow/transport.o $(BUILD)/host/undertow/tls_platform.o: $(MBEDTLS_STAMP) tests/host/undertow/tls_host_config.h

UT_TRANSPORT_OBJ = $(BUILD)/host/undertow/transport.o $(BUILD)/host/undertow/tls_platform.o \
                   $(BUILD)/host/undertow/util.o $(BUILD)/host/undertow/config.o $(BUILD)/host/undertow/url.o \
                   $(BUILD)/host/undertow/alloc.o
$(BUILD)/host/test_undertow_transport: tests/host/test_undertow_transport.c $(UT_TRANSPORT_OBJ) $(MBEDTLS_HOST_LIB)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $(MBEDTLS_HOST_CONF) -I$(MBEDTLS_DIR)/library $(filter %.c %.o %.a,$^) -o $@

# the certificates are the test's own (tests/host/undertow/certs/, made by make-certs.sh there)
test-undertow-transport: $(BUILD)/host/test_undertow_transport $(BUILD)/user/bin/undertow $(UNDERTOW_LINKCHECK)
	$(BUILD)/host/test_undertow_transport tests/host/undertow/certs
unittest: test-undertow-transport
.PHONY: test-undertow-transport
# 11/09/26 (the desktop applications, track chat, the review): ut_transport_read_now(), the read wchat's helper makes
# after poll(), on the transport test's own simulated network and TLS server (that file included whole)
$(BUILD)/host/test_wchat_transport: tests/host/test_wchat_transport.c tests/host/test_undertow_transport.c \
                                   $(UT_TRANSPORT_OBJ) $(MBEDTLS_HOST_LIB)
	@mkdir -p $(dir $@)
	@echo "HOSTLD $@"
	$(Q)$(HOSTCC) $(UT_HOSTFLAGS) $(MBEDTLS_HOST_CONF) -I$(MBEDTLS_DIR)/library tests/host/test_wchat_transport.c \
		$(filter %.o %.a,$^) -o $@
unittest-chat-transport: $(BUILD)/host/test_wchat_transport
	$(BUILD)/host/test_wchat_transport tests/host/undertow/certs
unittest: unittest-chat-transport
.PHONY: unittest-chat-transport

# tools/fetch-webdeps.py against local archives made by the test (nothing is downloaded), then the real thing
# checked: every extracted Mbed TLS file as it came from the archive, and rootfs/etc/ssl/cert.pem as pinned
test-webdeps: $(MBEDTLS_STAMP)
	$(PYTHON) -m unittest discover -s tests -p test_webdeps.py
	$(PYTHON) tools/fetch-webdeps.py --check
unittest: test-webdeps
.PHONY: test-webdeps

# -- the browser in QEMU (track F) --
# 10/11/26: the web fixtures (tools/web-fixtures.py: HTTP and HTTPS servers on 127.0.0.1 with a test CA made for each
# run, which needs an OpenSSL 3 openssl command) and the end-to-end harness's own logic (tools/qemu-web.py: the test
# initrd, a copy of the normal one that is never written, and its scenarios) on the host; then the browser in QEMU
# against those fixtures, with its transcripts in build/web-test/O<level>/. The images make and make usb-image build
# never hold the fixture CA: the harness makes its own initrd in a temporary directory.
WEB_TESTDIR = build/web-test/O$(O)
test-web-host:
	$(PYTHON) -m unittest discover -s tests -p test_web_fixtures.py
	$(PYTHON) -m unittest discover -s tests -p test_qemu_web.py
unittest: test-web-host

test-web: $(KERNEL) images
	$(PYTHON) tools/qemu-web.py --qemu $(QEMU) --kernel $(KERNEL) --initrd $(INITRD) --output-dir $(WEB_TESTDIR) --test
.PHONY: test-web test-web-host

# Standalone file-browser integration checks; uses temporary QEMU disk copies.
test-files: $(KERNEL) images
	$(PYTHON) tools/qemu-files.py --qemu $(QEMU) --kernel $(KERNEL) --disk $(DISKIMG) --initrd $(INITRD)
.PHONY: test-files
test: test-files

# Native GUI input and application behavior (10/10/26).
$(BUILD)/host/pointer.o: driver/pointer.c include/sys/pointer.h
	@mkdir -p $(dir $@)
	$(Q)$(HOSTCC) $(HOSTFLAGS) -Itests/host/gui_stubs $(HOSTKERN_FLAGS) -c $< -o $@
$(BUILD)/host/test_pointer: tests/host/test_pointer.c $(BUILD)/host/pointer.o $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
unittest: unittest-gui
unittest-gui: $(BUILD)/host/test_pointer
.PHONY: unittest-gui
# 10/17/26: the desktop's model is several files (shell/guipriv.h); Notepad and Files run against an in-memory file system
# 10/17/26 (the suite, docs/superpowers/plans/2026-10-17-gui-suite.md): the applications in files of their own
GUI_HOST_OBJ = $(patsubst %,$(BUILD)/host/kernel/shell/%.o,guicore guidraw guinote guifiles guidialog \
                 guiterm guimon guidisks guilog guiclock guiview guihex guichar guiclient guicalc) \
               $(BUILD)/host/kernel/driver/cp437.o $(BUILD)/host/kernel/driver/fbcore.o $(BUILD)/host/kernel/driver/font8x16.o
# each track's own model files beyond its stubs ($(BUILD)/host/kernel/shell/<name>.o), on a line of its own so that
# the tracks' merges are clean (the kernel takes every shell/*.c by itself)
# TERM:
GUI_TERM_OBJ = $(BUILD)/host/kernel/shell/guivt.o
# SYS:
GUI_SYS_OBJ = $(BUILD)/host/kernel/shell/guimeter.o
# TOOLS:
GUI_TOOLS_OBJ =
# MEDIA:
GUI_MEDIA_OBJ = $(BUILD)/host/kernel/shell/guibmp.o
GUI_HOST_OBJ += $(GUI_TERM_OBJ) $(GUI_SYS_OBJ) $(GUI_TOOLS_OBJ) $(GUI_MEDIA_OBJ)
# 11/05/26 (the desktop applications, track desk): the application registry (shell/guireg.c)
GUI_HOST_OBJ += $(BUILD)/host/kernel/shell/guireg.o
$(BUILD)/host/test_gui: tests/host/test_gui.c $(GUI_HOST_OBJ) $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $(filter %.c %.o,$^) -o $@
# 10/17/26: each track's applications against the in-memory file system and system of tests/host/gui_fake.c. The
# test and gui_fake.c are objects of their own, so that each has its own dependency file (test_guitools.c includes
# kernel/klog.c): compiled in one command, the last source's .d was the binary's only one
GUI_SUITE_TESTS = $(patsubst %,$(BUILD)/host/%,test_guiterm test_guisys test_guitools test_guimedia test_guisuite \
                    test_guiclient)
GUI_SUITE_TESTS += $(BUILD)/host/test_guidesk     # 11/05/26 (the desktop applications, track desk), run by unittest-desk
$(GUI_SUITE_TESTS): $(BUILD)/host/%: $(BUILD)/host/kernel/tests/host/%.o $(BUILD)/host/kernel/tests/host/gui_fake.o \
                                     $(GUI_HOST_OBJ) $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(filter %.o,$^) -o $@
-include $(wildcard $(BUILD)/host/kernel/tests/host/*.d)
unittest-gui: $(BUILD)/host/test_gui $(GUI_SUITE_TESTS)
	$(BUILD)/host/test_pointer
	$(BUILD)/host/test_gui
	$(BUILD)/host/test_guiterm
	$(BUILD)/host/test_guisys
	$(BUILD)/host/test_guitools
	$(BUILD)/host/test_guimedia
	$(BUILD)/host/test_guisuite
	$(BUILD)/host/test_guiclient

# 10/25/26 (windows for programs): kernel/win.c as it is, with stand-ins for the rest of the kernel (tests/host/test_win.c)
$(BUILD)/host/test_win: $(BUILD)/host/kernel/tests/host/test_win.o $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $^ -o $@
# 11/05/26 (track desk, the review of the ABI): kernel/win.c reads menus' text with driver/cp437.c's utf8_feed()
$(BUILD)/host/test_win: $(BUILD)/host/kernel/driver/cp437.o
unittest-win: $(BUILD)/host/test_win
	$(BUILD)/host/test_win
unittest: unittest-win
.PHONY: unittest-win

$(BUILD)/host/test_ps2mouse: tests/host/test_ps2mouse.c $(BUILD)/host/kernel/driver/ps2mouse.o
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
$(BUILD)/host/test_usbmouse: tests/host/test_usbmouse.c driver/usb/mouse.c $(BUILD)/host/kernel/driver/usb/mousedesc.o \
                             $(BUILD)/host/kernel/driver/hidpointer.o $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) tests/host/test_usbmouse.c $(BUILD)/host/kernel/driver/usb/mousedesc.o \
	    $(BUILD)/host/kernel/driver/hidpointer.o $(HOSTLIB_OBJ) -o $@
unittest-mouse: $(BUILD)/host/test_ps2mouse $(BUILD)/host/test_usbmouse
	$(BUILD)/host/test_ps2mouse
	$(BUILD)/host/test_usbmouse
unittest: unittest-mouse
.PHONY: unittest-mouse

# Read-only firmware AML export, including runtime mapping ownership.
$(BUILD)/host/test_acpidump: tests/host/test_acpidump.c $(BUILD)/host/kernel/kernel/acpi.o $(BUILD)/host/kernel/shell/acpidump.o \
                             $(BUILD)/host/kernel/driver/amlfield.o $(HOSTLIB_OBJ)   # 10/25/26: acpi.c reads \_S5_ (B4)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
$(BUILD)/host/test_acpidump $(BUILD)/host/kernel/kernel/acpi.o: HOSTKERN_FLAGS += -fgnu89-inline
unittest-acpi: $(BUILD)/host/test_acpidump
	$(BUILD)/host/test_acpidump
	$(PYTHON) -m unittest discover -s tests -p test_acpi_fetch.py
unittest: unittest-acpi
.PHONY: unittest-acpi

# Bounded DesignWare I2C PIO over a simulated finite-FIFO controller.
$(BUILD)/host/test_i2cdw: tests/host/test_i2cdw.c $(BUILD)/host/kernel/driver/i2cdw.o
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $^ -o $@
unittest-i2c: $(BUILD)/host/test_i2cdw
	$(BUILD)/host/test_i2cdw
unittest: unittest-i2c
.PHONY: unittest-i2c

# Bounded firmware fields and HID reports used by the native touchpad binding.
# 10/26/26: their .d files (-MMD) make the headers prerequisites too, which gcc must not be given to compile
$(BUILD)/host/test_amlfield: tests/host/test_amlfield.c $(BUILD)/host/kernel/driver/amlfield.o $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $(filter-out %.h,$^) -o $@
$(BUILD)/host/test_i2chid: tests/host/test_i2chid.c $(BUILD)/host/kernel/driver/i2chid.o
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $(filter-out %.h,$^) -o $@
$(BUILD)/host/test_hidpointer: tests/host/test_hidpointer.c $(BUILD)/host/kernel/driver/hidpointer.o $(HOSTLIB_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) $(filter-out %.h,$^) -o $@
TOUCHPAD_TEST_OBJ = $(BUILD)/host/kernel/driver/amlfield.o $(BUILD)/host/kernel/driver/i2chid.o \
	$(BUILD)/host/kernel/driver/hidpointer.o $(HOSTLIB_OBJ)
$(BUILD)/host/test_touchpad: tests/host/test_touchpad.c driver/touchpad.c $(TOUCHPAD_TEST_OBJ)
	$(Q)$(HOSTCC) $(HOSTFLAGS) $(HOSTKERN_FLAGS) -fgnu89-inline -ffunction-sections -fdata-sections \
		tests/host/test_touchpad.c $(TOUCHPAD_TEST_OBJ) -Wl,--gc-sections -o $@
unittest-touchpad: $(BUILD)/host/test_amlfield $(BUILD)/host/test_i2chid $(BUILD)/host/test_hidpointer $(BUILD)/host/test_touchpad
	$(BUILD)/host/test_amlfield
	$(BUILD)/host/test_i2chid
	$(BUILD)/host/test_hidpointer
	$(BUILD)/host/test_touchpad
unittest: unittest-touchpad
.PHONY: unittest-touchpad

# A verified build-only patch fixes partial TLS 1.3 transform cleanup in 3.6.7.
# Both target and host use this same generated file; the vendor extraction stays pristine.
MBEDTLS_PATCHED = $(BUILD)/mbedtls-patched/ssl_tls13_keys.c
MBEDTLS_PATCH = third_party/patches/mbedtls-3.6.7-tls13-cleanup.json
$(MBEDTLS_PATCHED): $(MBEDTLS_DIR)/library/ssl_tls13_keys.c $(MBEDTLS_STAMP) $(MBEDTLS_PATCH) tools/patch-webdeps.py
	$(PYTHON) tools/patch-webdeps.py --source $< --patch $(MBEDTLS_PATCH) --output $@

$(BUILD)/user/mbedtls/ssl_tls13_keys.o: $(MBEDTLS_PATCHED) user/undertow/tls_config.h user/undertow/tls_platform.h
	@mkdir -p $(dir $@)
	$(Q)$(CC) $(MBEDTLS_CFLAGS) -I$(MBEDTLS_DIR)/library -c $< -o $@

$(BUILD)/host/mbedtls/ssl_tls13_keys.o: $(MBEDTLS_PATCHED) user/undertow/tls_config.h user/undertow/tls_platform.h tests/host/undertow/tls_host_config.h
	@mkdir -p $(dir $@)
	$(Q)$(HOSTCC) $(HOSTFLAGS) -MMD -MP $(MBEDTLS_HOST_CONF) -I$(MBEDTLS_DIR)/library -c $< -o $@

test-webpatch:
	$(PYTHON) -m unittest discover -s tests -p test_webpatch.py
unittest: test-webpatch
.PHONY: test-webpatch
