# SurfOS: notes for AI sessions

SurfOS is a 2004 hobby kernel for 32-bit x86 (Multiboot, ring-0 shell, pre-emptive
tasks, demand-paged kernel heaps) that was restored from printouts in 2026. Branch
`master` is the restoration; `ai-dev` is where the kernel grows. Read `docs/README.md`
first; it points to the architecture map, the code audit and the roadmap.

`surfcpu/` holds SurfCPU (a RISC-V CPU and SoC for the Arty A7 FPGA) and `arch/riscv32/` +
`boards/` the RISC-V port of SurfOS, on this branch since 10/31/26; read `surfcpu/CLAUDE.md` for
that work. The x86 kernel stays at the top of the tree. The shared kernel (`kernel/`, `fs/`,
`mm/`, `shell/`) builds for both: a change there passes the suites below and `make -C surfcpu
test-os-qemu` (RISC-V QEMU: `boards/qemu_virt/test_os.py`, which has no display), and a change to
the console also `make -C surfcpu test-soc-system-boot` (the Arty's VGA pins). What machine mode
lacks is in `arch/riscv32/absent.c`.

## Build, run, test

Requirements: `gcc` with 32-bit support (`gcc-multilib` on Debian/Ubuntu), `binutils`,
`nasm`, `qemu-system-x86`, `python3`. For `make iso`: `grub-pc-bin`, `xorriso`, `mtools`.
For `make usb-image`: `grub-common`, `grub-efi-amd64-bin`, `mtools`; for `make test-usb`:
`qemu-system-x86_64` and OVMF (`ovmf`). On macOS use `devenv/` (Docker builds, host QEMU runs).

```
make              # build/O0/surfos.bin (O=2 for an optimised build)
make run          # boot in QEMU on this terminal over the serial console; Ctrl-A x quits
make test         # headless boot + smoke test over the serial console; exit code 0 = pass
make test-all     # the smoke test at -O0 and -O2
make unittest     # host tests: blibc, the Multiboot 2 parser + free-frame ranges, the framebuffer renderer, USB/NCM parsing,
                  # partition tables (+ sfdisk/sgdisk cross-checks), mkfs (+ fsck.fat), the user C library,
                  # the prompt renderer, code page 437 and the UTF-8 decoder, the console's pager (test_pager),
                  # telnetd's protocol and its poll loop against a simulated kernel (test_telnet, test_telnetd),
                  # PCI configuration space as lspci -v reads it (test_pciinfo), the development loop's host side (test_devloop.py),
                  # Wi-Fi: crypto (test_crypto), the WPA2 supplicant against a simulated AP (test_wpa), 802.11 frames (test_ieee80211),
                  # Intel's firmware files (test_iwlfw: hand-made ones, and the real ones when firmware/ has them),
                  # the network manager's files: settings.conf, networks.conf, the lease timers (test_netcfg),
                  # httpd's HTTP protocol (test_httpd), surfsh's parser and expansions (test_surfsh),
                  # surfsh's line editor: keys, Ctrl+R, history expansion, Tab (test_editor),
                  # ftpd's FTP protocol (test_ftp), fetch's reading of HTTP responses (test_fetch),
                  # multicast DNS messages (test_mdns), the block cache and FAT over RAM disks that refuse
                  # writes or are pulled out at every write, with a save pulled at each of its writes (test_fatfs),
                  # programs' windows: the kernel's window object (test_win) and the desktop's side (test_guiclient),
                  # the web browser's window: its page model, its layout and painting, the browser itself
                  # (test_wundertow_doc, test_wundertow_layout, test_wundertow_browser), and 11/1/26 its pictures,
                  # its helpers and its forms (test_wundertow_image, test_wundertow_load, test_wundertow_form),
                  # 11/01/26 style sheets against hostile bytes, the cascade, linked sheets
                  # (test_wundertow_css, test_wundertow_style, test_wundertow_sheets);
                  # 11/02/26, the command-line suite: regex, strtod, libm, getopt, sed, awk, bc, diff and patch,
                  # deflate, gzip, tar, unzip, telnet and ftp, top, watch, the manual (test_man.py: every name has a
                  # page), fsck (test_fsck, test_fsckcmd, test_fsckheap); sanitizer runs stay out of it (Mac only);
                  # 11/09/26, the desktop applications: the window calls' menus, paste, choosers and theme (test_win),
                  # the desktop's side, its registry and the keyboard's scan codes (test_guiclient, test_guidesk,
                  # test_keyscan), the toolkit and its demonstration on a fake desktop (test_gk, test_wkit,
                  # test_gksecret: no secret left in freed memory), libsurf's pictures (test_image_save,
                  # tests/test_image_files.py, tests/test_image_jpeg.py), the Image Viewer
                  # (test_wview), SYS_netctl and Settings (test_netctl, test_wsettings, test_wsettings_win), the
                  # Spreadsheet (test_wsheet, test_wsheet_win), the Code Editor (test_wcode, test_wcode_save,
                  # test_wcode_win), Paint (test_wpaint, test_wpaint_files, test_wpaint_window), Chat (test_wchat,
                  # test_wchatwin), Mines, Solitaire and Swell (test_wmines, test_wsolitaire, test_wswell, each with
                  # its _window test)
                  # 12/10/26, the games pack: Snake, Sudoku, Chess, the Text Adventure (test_wsnake, test_wsudoku,
                  # test_wchess, test_wstory, each with its _window test; unittest-gamespack)
                  # 11/30/26, the C toolchain: what the stages share (test_tc), each stage's host test and its comparison
                  # with GNU's tool in the devenv (test_cpp, test_cc1, test_as, test_ld, test_make, test_driver, each
                  # with an oracle beside it under tests/host/<stage>/), libcc's divisions (test_libcc), the corpus
                  # of tests/cc through the real toolchain, the mixing test with GCC's objects, the bootstrap on the
                  # Linux shim (tests/cc/bootstrap.py); on the Mac the parts that run i386 programs say they are skipped
make TC=surf      # the user programs built by SurfOS's own toolchain (the host-built cc, SurfOS's ld) into build/surf,
                  # an initrd of its own; six programs stay GCC's there. TC_LD=1 (or check): only the linker is SurfOS's
make test-surf    # the smoke test against a TC=surf initrd, at -O0 and -O2 (not a part of test-all)
make test-tc-rt-bootstrap  # on SurfOS in QEMU, cc builds itself: the second and third cc are the same bytes
make usb-image    # build/usb/surfos-ideapad-15iil05.img: GPT + FAT32 + GRUB for UEFI (docs/USB-BOOT.md)
make test-usb     # boot that image under OVMF from emulated USB sticks: 26 scenarios (tools/qemu-usb.py)
make test-mkusb   # tests of the image builder (tools/mkusb.py); the image tests need mtools
make test-devloop # tools/devloop.py's logic, the data stick image (tools/mkimage.py devstick), the build id
make test-web     # deterministic Undertow HTTP/HTTPS, certificates, console, Wi-Fi/USB Ethernet in QEMU
                  # (10/25/26: and wundertow --layout over HTTPS and HTTP, refused as Undertow refuses)
make test-tcp     # the TCP stack against hand-made segments: tools/qemu-tcp.py (+ rawnet.py), QEMU 7.2 or later
make debug        # QEMU paused with the gdb stub; gdb build/O0/surfos.bin -ex 'target remote :1234'
make iso          # GRUB ISO for real hardware or other emulators (carries the initrd as a module)
make images       # build/images/test.img (MBR + FAT16 partition) and initrd.tar (rootfs/ + the user programs); run/test attach them;
                  # foreign-fat32.img (made by mkfs.fat + mcopy: long, accented, macOS-style names) for the storage scenario
make user         # just the user programs, build/O0/user/bin/
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --shell ps memstat     # ad hoc commands
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --disk build/images/test.img --initrd build/images/initrd.tar --shell lsblk
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --initrd build/images/initrd.tar --scratch 64 --shell 'fdisk rd1'  # a blank ramdisk rd1 to partition and format
# the harness gives QEMU a user-mode network (gateway 10.0.2.2) with port forwards to guest ports 7 and 23 (telnet: q.ports['telnet']) and a host HTTP server (httpport= on the kernel command line)
# 10/17/26: and to guest ports 80 and 8080 (httpd, the web server: q.ports['www'], q.ports['www2'])
# 10/24/26: and to guest port 21 and four passive ports, each to the same port of the guest (ftpd: q.ports['ftp'];
# a step 'ftpd on ... {ftp_pasv_range}' gets the range); the guest reaches a listener of the host as 10.0.2.2
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --screen --keys 'help\n'  # VGA text dump
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --initrd build/images/initrd.tar --append shell=kernel --shell ps   # the ring-0 shell (≋#>)
python3 tools/qemu-run.py --kernel build/O0/surfos.bin --initrd build/images/initrd.tar --append profile=laptop --shell drivers acpi
python3 tools/qemu-usb.py --image build/usb/surfos-ideapad-15iil05.img --shell drivers   # UEFI boot, serial
python3 tools/qemu-usb.py --image build/usb/surfos-ideapad-15iil05.img --screen --keys 'help\n'  # no serial: keyboard + framebuffer
python3 tools/qemu-usb.py --image build/usb/surfos-ideapad-15iil05.img --extra '-netdev user,id=n0 -device usb-net,bus=xhci.0,netdev=n0' --shell lsusb dhcp 'ping 10.0.2.2'  # a USB Ethernet adapter
python3 tools/qemu-usb.py --image build/usb/surfos-ideapad-15iil05.img --extra '-drive if=none,id=d1,format=raw,file=/tmp/stick.img -device usb-storage,bus=xhci.0,drive=d1,removable=on' --shell lsblk 'fdisk usb1'  # a data stick (--extra splits at spaces: no spaces in the path)
python3 tools/qemu-usb.py --image build/usb/surfos-ideapad-15iil05.img --test --scenario storage   # one scenario
```

Every change must build with `make` and pass `make test-all` before it is committed;
a change to the boot path, memory setup, console, timer, keyboard, the USB stack or anything
`profile=laptop` touches must also pass `make test-usb` (at -O0 and -O2) and `make unittest`.
Add a smoke-test step in `tools/qemu-run.py` (the `SMOKE` table) when you add a
shell command or a kernel feature that the shell can exercise, and a check in
`tools/qemu-usb.py` when it matters on the laptop.

## Layout

```
boot/      Multiboot 1 + 2 entry (boot.S), grub.cfg for the ISO, grub-usb*.cfg for the USB image
kernel/    gdt, interrupts + ISR stubs (traps.asm), scheduler (task.c), process.c (spawn, ELF), syscall.c, console, tty, keyboard, timer, panic,
           pty.c (pseudo-terminals: a tty with a stream console; pty_open() etc. for the desktop's Terminal), proc.c (procinfo, detach),
           win.c (10/25/26: windows for programs, SYS_winopen and SYS_winctl: a window is a descriptor; the desktop's side),
           netctl.c (11/05/26: SYS_netctl, call 55, for Settings: six reads, a setting put in force, the Wi-Fi jobs on
           a thread of its own; a passphrase becomes the key at once and is wiped),
           multiboot.c + multiboot2.c (boot information), cpu.c (CPUID, CR0/CR4, PAT), acpi.c, apic.c (laptop profile),
           autonet.c (the kernel word autonet: a link, a lease and telnetd at boot, for development builds),
           netman.c (the network manager: the settings and saved Wi-Fi networks in surfos-config/ on the stick SurfOS
           was started from, read at boot and written when they change; the Wi-Fi keeper, Ethernet's DHCP, lease
           renewals, telnetd at startup)
mm/        physical page stack + reservations (pmm.c, memrange.c), paging (+ large/temporary mappings), kernel heap (kalloc), 1:1 DMA heap, uvm.c
driver/    serial console, PCI (+ id tables; pciinfo.c: configuration space for lspci -v and wifiinfo), driver table, block layer (bdev.c: buses, the format rule; ramdisk, ATA), partition tables
           (parttab.c: parsing and change plans, host-tested; part.c: registering, the boot drive, writing), e1000 NIC, parallel port, DMA, floppy, 3c905B NIC,
           framebuffer.c + fbcore.c + font8x16.c (the UEFI console: 256 code page 437 glyphs made by tools/bdf2c.py from
           fonts/spleen-8x16.bdf and fonts/surfos-symbols.bdf, with their licences; 10/25/26 font12x24.c and font16x32.c
           from Spleen 12x24 and 16x32, fbfont.c chooses: 12x24 on the laptop's 1920x1080, font= otherwise),
           cp437.c (the character set, the UTF-8 decoder)
           The framebuffer also provides kernel-only software 2D drawing and revocable graphics sessions (docs/GRAPHICS.md).
           The `gui` desktop uses these sessions; `pointer.c`, `ps2mouse.c` and `usb/mouse.c` provide native mouse input (docs/GUI.md).
           usb/: xhci.c (USB 3 host controller, polled), usb.c (enumeration, the usb thread, lsusb),
           usbnet.c (CDC ECM/NCM Ethernet adapters as eth0), msc.c (USB sticks: Bulk-Only Transport + SCSI, as usb0, usb1, ...),
           usbdesc.c (descriptor and NCM parsing, host-tested)
fs/        VFS (mounts, paths, files, descriptors, rename, statfs), block cache, tarfs (initrd), FAT12/16/32 (fat.c), mkfs (fat_mkfs.c), devfs
           (/dev/kmsg too), poll.c (poll(): vnode_ops->poll, poll_wake()), pipe.c (10/24/26: pipes, SYS_pipe: 8 KB, 32 at most)
net/       the net thread and buffers, Ethernet, ARP, IPv4, ICMP, UDP, TCP, DHCP client (leases kept and renewed), DNS resolver;
           10/25/26: multicast DNS (mdns.c the responder, `mdns on`: name.local; mdns_wire.c its messages, host-tested);
           netcfg.c (the text of the settings files and the lease timers: pure, host-tested); sock.c (TCP connections as
           programs' descriptors); routing over several interfaces (by source address, then subnet, Ethernet before Wi-Fi);
           wlan/: the 802.11 station layer (wlan.c: scan list, joining, wlan0; ieee80211.c: frames, host-tested) and the
           WPA2 supplicant (wpa.c); interfaces in include/net/wlan.h and include/net/wpa.h
lib/crypto/ SHA-1/256, HMAC, PBKDF2, the 802.11 PRF, AES-128, key wrap, an RDRAND-fed HMAC-DRBG (include/crypto/crypto.h)
user/      user programs: user.ld, libsurf (crt0, a small C library: stdio, stdlib, string, ctype, dirent, time, errno, the
           environment; 10/25/26 libgui, gui.h: windows on the desktop, gui.c and guikit.c over the kernel's drawing kit
           built in as fbcore.c, font8x16.c, guidraw.c and guicalc.c), include/ (the standard headers, surf.h, gui.h),
           bin/*.c (built into the initrd's /bin: sh, edit, ls, cp, mv,
           rm, mkdir, df, fstest, pagetest, kcmdtest, nettest, ptytest, pipetest (pipes, spawnx and waitx), fputest (10/25/26:
           floating point, two programs' registers at once, printf's %f %e %g), wintest (the window calls; wintest tty
           names its terminal), wdemo and wcalc (windows through libgui), memhog (10/25/26: all the memory a program
           may have; stack, hold MS), toobig (10/25/26: too big to load under QEMU, for init's retry), env, the filters grep
           sort uniq tail tee tr seq (lineutil.h), less (10/25/26: a screenful at a time, on the alternate screen), find du xargs cut
           sha256sum (10/25/26; sha256sum links Mbed TLS), rx (one file from the network), nc (10/24/26: connections by hand, files to
           and from the Mac's nc), ...), surfsh/ (the SurfOS shell: main, editor, complete, parse (a tree), unparse, expand (parameters, $( ), splitting),
           vars (variables, the environment, functions), arith ($(( ))), glob (wildcards), exec (pipelines, redirections,
           a new surfsh for a subshell, compound commands, Ctrl+C), run (PATH), jobs (job control: jobs fg bg wait kill,
           Ctrl+Z), util, builtins, script (the builtins of scripts), test, printf; host-tested by tests/host/test_surfsh.c,
           the editor (Ctrl+R, !!, Alt+.) and complete by tests/host/test_editor.c),
           undertow/ (HTTP/HTTPS text browser: URL, transport/TLS, HTTP, HTML, history, view, editor, commands; docs/UNDERTOW.md),
           wundertow/ (10/25/26: the web browser in a window: doc the page as boxes, font, layout, paint, browser the
           window's model, main; Undertow's HTTP, TLS and HTML scanner; docs/UNDERTOW.md "In a window"; 11/1/26 image*
           the picture decoders (11/05/26: libsurf's now, image.h), form forms, find, loader, loadproc and pump the
           window's helpers, helper a helper;
           11/01/26 css the style sheet parser, docstyle the cascade onto boxes and runs, sheets a page's linked
           sheets through the loader, fontmetrics the width table tools/fontmetrics.py makes for proportional text
           from the console's fonts),
           telnetd/ (the telnet server: main the commands, server the poll loop, telnet the protocol),
           httpd/ (the web server: main the commands, server the poll loop, http the protocol; docs/USB-BOOT.md section 16),
           ftpd/ (10/24/26, the file transfer server: main the commands, server the poll loop, ftp the protocol;
           docs/USB-BOOT.md section 17, ARCHITECTURE.md section 22),
           fetch/ (10/25/26, downloads over HTTP and HTTPS: main the download, fetchhttp the response read as
           Undertow reads it, host-tested; linked with Undertow's url, config, util and transport, the last with
           one accessor added: ut_transport_eof_clean(), whether TLS ended with close_notify),
           wclock/ (10/26/26, the desktop's Clock as a program, stage C12: clock.c the model, host-tested by
           test_wclock; main.c its window through libgui; the desktop's Apps > Clock starts it), wcharmap/
           (10/26/26, the Character Map likewise: charmap.c, test_wcharmap, main.c);
           11/02/26, the command-line suite (docs/superpowers/plans/2026-11-01-cli-suite.md, an account per track):
           libsurf's regex.c (POSIX, leftmost-longest, bounded in time), strtod.c, math.c (in integers, the same bits
           everywhere), getopt.c, system.c (system, popen), inflate.c, deflate.c, crc32.c; bin/ sed, grep -E, cmp,
           comm, join, paste, fold, nl, rev, basename, dirname, od, base64, strings, file, tree, cal, top, watch, man
           (manutil.h: the pages' aliases), libtest, and saveutil.h (a file replaced as edit saves it); diff/ (diff
           and patch), awk/, bc/, gzip/ (gzip, gunzip, zcat), tar/, unzip/, telnet/, ftp/;
           11/09/26, the desktop applications (docs/superpowers/plans/2026-11-05-desktop-apps.md, an account per
           track): libsurf's toolkit gk*.c (gk.h: widgets, boxes, menus, the desktop's choosers, the gk_next() loop;
           a program's whole window code runs on the host against tests/host/gk_fake.c, a fake desktop) and its
           pictures image*.c (image.h: BMP, PNG, GIF and JPEG read, BMP and PNG written); the programs wkit/ (every
           widget), wview/ (the Image Viewer), wsettings/ (Settings), wsheet/ (the Spreadsheet), wcode/ (the Code
           Editor), wpaint/ (Paint), wchat/ (Chat, an IRC client, its connection in a helper process), wmines/,
           wsolitaire/ and wswell/ (the games): each a model without system calls, host-tested, and a window on gk.h
           12/10/26, the games pack: wsnake/, wsudoku/, wchess/ (the rules, an alpha-beta engine) and wstory/ (a
           Z-machine for interactive fiction; tools/zstory.py assembles the original stories in rootfs/share/stories)
           11/30/26, the C toolchain (docs/superpowers/plans/2026-11-22-c-toolchain.md, an account per track;
           ARCHITECTURE.md section 26): cc/ holds the stages as libraries, each with one entry point and no system
           call (tc.h says the rules; tcbuf.c and tcfile.c are what they share): cpp/ the preprocessor, cc1/ the
           compiler proper (only inside cc), as/ the assembler, ld/ the linker with ar and nm, driver/ cc itself,
           rt/ libcc.a (the 64-bit divisions); make/ is make. Programs cc, cpp, as, ld, ar, nm, make; the sysroot is
           the initrd's /initrd/include and /initrd/lib (crt0.o, libsurf.a, libcc.a, libm.a), a first program in
           rootfs/share/cc. libsurf's system call is surf_syscall() in sysgate.S (no inline assembly in user/)
lib/blibc/ the in-tree libc (printf, strings, getch, ctype, CMOS time)
driver/wifi/ wlansim.c: a simulated Wi-Fi chip and access points, only with the kernel word wlansim (tests);
           iwl_fw.c: Intel's firmware files (the TLV container, include/sys/iwl_fw.h, host-tested); iwl.c: the
           laptop's Intel 9560 (profile=laptop only; registers in include/sys/iwl_reg.h): PCI, power, wlan ops;
           iwl_trans.c: its firmware transport (context info, receive, command and transmit queues, polled);
           iwl_mac.c: the firmware's configuration, scans, joining (open and WPA2, 802.11n), keys, frames
           in and out; iwl_priv.h what they share (docs/superpowers/plans/2026-10-09-wifi.md)
firmware/  Intel's firmware for the laptop's card, fetched by tools/fetch-firmware.py (pinned, SHA-256 checked;
           devenv/build-usb.sh runs it); never committed; the USB image's initrd carries it in /lib/firmware/
shell/     the ring-0 shell and the kernel's commands (main.c: the table, shell_run_command() for SYS_kcmd), prompt.c (the SurfOS
           prompt, also built into libsurf), fdisk.c, fscmd.c (mkfs, mount, umount, eject, df, mv, fsbench),
           fsckcmd.c (11/02/26: fsck, which checks only; fs/fat_check.c is its checker), selftest.c, demos,
           settings.c (the settings command), wifi.c (wifi, with save, saved, forget, connect; wlansim on|off for the tests);
           the desktop (docs/GUI.md): gui.c (the command, the session) and guifs.c (files on the VFS) in the kernel; the
           model, host-tested by test_gui: guicore.c (windows, menus, the small apps), guinote.c (Notepad), guifiles.c
           (Files), guidialog.c, guidraw.c; 10/17/26 the suite (docs/superpowers/plans/2026-10-17-gui-suite.md):
           applications in files of their own behind struct gui_app's table (guiterm.c + guivt.c, guimon.c,
           guidisks.c + guimeter.c, guilog.c, guiclock.c (10/26/26: only the entry that starts the program wclock),
           guiview.c (11/05/26: the entry that starts wview) + guibmp.c, guihex.c, guichar.c (10/26/26: the entry that
           starts wcharmap)), the kernel's
           side struct gui_sys (guisys*.c),
           host-tested by test_gui* against tests/host/gui_fake.c, on the screen by qemu-usb.py's guiapps scenario;
           10/25/26 programs' windows in the desktop (docs/superpowers/plans/2026-10-25-app-windows.md): guiclient.c,
           in the slots after the fixed windows, through struct gui_sys's win_* calls, host-tested by test_guiclient;
           11/05/26 (the desktop applications, track desk) programs' menus, choosers, paste, keys and the theme there,
           the registry of /initrd/apps (guireg.c), screenshots and the preferences, host-tested by test_guidesk
include/   surfos/ kernel headers, mm/, sys/ driver headers, fs/ (vfs.h, bcache.h), net/, libc headers
tools/     qemu-run.py test harness (with a telnet client), mkimage.py (disk image, initrd with its build id, the data stick),
           mkusb.py (the USB image), qemu-usb.py (its UEFI boot tests), bdf2c.py, qemu-tcp.py + rawnet.py (TCP against
           hand-made segments), devloop.py (development builds onto the laptop over the network),
           fontmetrics.py (11/01/26: the browser's proportional widths from the console's fonts)
tests/     host/ unit tests (blibc, boot information, framebuffer, USB parsing, partitions, mkfs, the C library, the telnet
           protocol, telnetd's loop, the network manager's files), test_part_tools.py,
           test_mkusb.py, test_devenv.py, test_devloop.py
           cc/ (11/30/26) the C toolchain's corpus: programs with GCC's output kept, run.py (--mode linux: against
           linuxrt/, libsurf on Linux's system calls, so i386 programs run in the devenv without QEMU), surfcc.py
           (TC=surf's wrapper), bootstrap.py and bootstrap_surfos.py
rootfs/    contents of the initrd (build/images/initrd.tar), block device rd0; www/ is the sample site httpd serves;
           man/ (11/02/26) the manual, a page a name, which `man` reads from /initrd/man; apps/ (11/05/26) the
           registry: a <name>.app a program, its title, icon and types (the format in rootfs/apps/README)
devenv/    Docker toolchain and host QEMU wrappers: build.sh, run.sh, build-usb.sh, test-usb.sh, run-usb.sh
docs/      ARCHITECTURE.md, CODE-AUDIT.md, ROADMAP.md, USB-BOOT.md, hardware/ (the IdeaPad record), superpowers/plans/ (the brief)
```

## Conventions

* Stay inside the architecture described in `docs/ROADMAP.md` section 1: 32-bit,
  monolithic, Multiboot 1, 8259 PIC + PIT, software task switching. The laptop port
  (milestone M7) widened it: Multiboot 2 from GRUB on UEFI, a framebuffer console, the
  ACPI tables and the boot CPU's local APIC (virtual wire, its timer as a fallback) are
  in scope; x86-64, SMP and I/O APIC routing are not. The USB stack (milestone M8) polls the
  xHCI event ring from a kernel timer rather than relying on the controller's interrupt.
* Storage safety (milestone M9): `bdev_may_format()` in `driver/bdev.c` is the only rule
  for what may be repartitioned or formatted: USB drives and ramdisks, never an ATA
  (internal) disk, never the SurfOS boot drive (`protect`, set by `driver/part.c` from the
  volume label SURFOSUSB, or since 10/17/26 from the serial number GRUB passes as
  `bootvol=`), never anything read-only, gone or mounted. Anything new that
  writes a partition table or a file system goes through it, shows what it will change and
  asks for the device's name. Nothing mounts a USB drive by itself, with one exception
  (below). The boot drive mounts read-only, except the volume SurfOS was started from on a
  stick made bootable by copying files onto it (`bdev_boot_volume`, `bdev_mount_readonly()`;
  the owner approved writing it, 2026-10-17, docs/USB-BOOT.md section 14): every mount
  decision goes through that function. The exception (2026-10-17, the network manager):
  kernel/netman.c mounts the volume SurfOS was started from (`bdev_boot_vol()`) on `/.netman`
  (read-only to read) for the moment it reads or writes `surfos-config/`, holds that mount
  or the owner's (`vfs_hold_mount()`) meanwhile, and unmounts its own again; never another
  device. 10/25/26 (track A, A10, approved by the owner): the same way, and only these two
  files besides the settings: surfsh's `surfos-config/surfshrc` (only read) and
  `surfos-config/history` (read, and written only while the owner's `history` setting is on),
  through `/dev/config` (fs/devfs.c, `netman_file_read()`, `netman_file_write()`).
* Network connections and terminals (milestone M11): a TCP connection or listening socket
  is a descriptor (`include/surfos/sock.h`, `net/sock.c`); a pseudo-terminal
  (`include/surfos/pty.h`, `kernel/pty.c`) is a tty whose console is a byte stream that
  the holder of its master reads, and a master's write never waits. Whatever changes a
  descriptor's readiness calls `poll_wake()`, and a vnode's poll op never does. A kernel
  thread never belongs to a pty session (`task_alloc()` puts it on F1), and a pty's hangup
  kills its processes with the kill that waits for the end of the call, without the
  2-second fallback (a kernel command is never killed holding a lock). A line-mode Ctrl+C
  always gets through (it ends an escape sequence and drops type-ahead); after type-ahead
  is dropped, the serial line and ptys skip input until it pauses for 200 ms (`TTY_SKIP`),
  so the rest of a paste never runs in pieces. `telnetd` has no login or encryption by the
  owner's choice: never start it by itself. The exceptions are the kernel word `autonet`
  (kernel/autonet.c), which only GRUB's development entry passes (docs/USB-BOOT.md section 13),
  and the owner's own setting `telnetd = on` in surfos-config/settings.conf on their stick
  (kernel/netman.c, docs/USB-BOOT.md section 15), off unless they set it. autonet starts it
  only for an Ethernet link, the setting only for an address on Ethernet or a WPA2 Wi-Fi
  network (`netman_trusted()`), never for an open network, and while a server runs or is to
  start the Wi-Fi keeper joins no open network by itself (`netman_telnet_exposed()`): keep it
  so. networks.conf is never written with a password in it (a part kept as it was that has
  one makes the change refused).
  `httpd` (10/17/26) only sends the files of the folder it was given, and never starts by
  itself either.
  `ftpd` (10/24/26) has no logins either, by the owner's choice for telnetd: it reaches only
  the files of the folder it was given (never `/dev` or `/.netman`), takes a data connection
  only from the client's own address and connects out only to it (ports from 1024: no FTP
  bounce), never starts by itself, and while any ftpd runs the Wi-Fi keeper joins no open
  network by itself (`netman_ftp_exposed()`): keep it so.
  A listener's backlog is 4 unless its program asks for up to 8 (`SYS_listen`'s second
  argument, `tcp_listen_backlog()`, 10/17/26). 10/24/26: a program's connection may be
  half-closed (`shutdown(SHUT_WR)`: reads go on to the other end's FIN), name both its ends
  (`tcp_addrs()`), and be opened without a wait (`tcp_connect_start()`: poll for POLLOUT);
  a server's loop never waits for one client, so it opens its connections that way.
* Wi-Fi passwords (2026-10-09, 2026-10-17): an agent never asks for, types, logs or stores
  the owner's password; tests use wlansim's test network. SurfOS keeps a saved network's key
  (the PMK) in networks.conf on the owner's stick, at the owner's request, never the password,
  and nothing prints or logs a key.
* Windows for programs (milestone M12, 10/25/26: kernel/win.c, include/surfos/win.h): a window is a
  descriptor of its program's (a vnode of winfs) and a desktop's registration one of the desktop's task, so
  either's end, also by a reap, lets go; pixels are copied in during the program's WIN_PRESENT, never shared
  (no kernel frame is mapped into ring 3); a window's buffer is the kernel's, filled with its background before
  anything sees it; every user pointer and size is checked first (`user_buf()`, 64-bit arithmetic for a
  rectangle's span, a stride of at most WIN_STRIDE_MAX); a window goes only to the desktop of its program's
  terminal (its console, or a pty its Terminal adopted: -ENODEV otherwise, telnet's ptys included); the budgets
  are WIN_PER_DESK windows and WIN_DESK_BYTES per desktop, WIN_MAX and WIN_ALL_BYTES in all. kernel/win.c takes
  only short interrupts-off sections and no mutex, allocates and frees with interrupts on, never calls the
  framebuffer, and is never called from inside a `framebuffer_graphics_draw()` callback. Keep it so, and give
  anything new a scenario in tests/host/test_win.c (each ends with nothing allocated). The desktop's side
  (shell/guiclient.c, host-tested by test_guiclient) gives a program's window the pointer over its content (a
  press holds it until every button is up; the corner grip stays the desktop's) and, once it has the focus,
  every key but Ctrl+G. The close button sends CLOSE; 11/09/26: pressed again, while the program reads its events,
  it sends CLOSE again, and the third press asks "End the program?" (Cancel first), however slow the presses; a
  press while a CLOSE waits unread (the program is stuck or busy) asks at once, and Cancel counts the presses
  from none again, so the program's own question comes back. A new window never takes the
  focus by itself (the review of 10/25/26: keys typed into the Terminal, a password say, stay there), but for
  the first window of a program the launcher just started and that of the focused Terminal's foreground job,
  a job its session's shell made (`win_adopt_shell()`; CODE-AUDIT T14 is why the foreground alone is not
  enough): keep it so. A windowed program may use floating point: since track B's B2 the kernel keeps each
  program's registers across task switches (libgui itself draws in whole pixels). Apps > Run
  program... starts a program on the desktop's console with /dev/null for its input, detached (init collects
  it); the desktop starts nothing by itself.
* The desktop applications' window calls (11/05/26, track desk; include/surfos/win.h says each exactly): WIN_MENU
  (a program's menus in the desktop's bar: a submenu a level deep, Help items merged into the desktop's Help,
  shortcut text; UTF-8 as the console draws it, and no title that passes for the desktop's), WIN_PASTE (the
  desktop's clipboard, the focused window's own copy first), WIN_DIALOG and WIN_TAKE (the desktop's Open, Save as
  and Choose folder choosers: asked only after the user's input since the last request, their title bars naming
  the program and its pid, answered by number, the answer's place in the queue kept), WIN_THEME and WIN_EV_THEME
  (the theme's colours by role), keys with their modifiers and repeats (WIN_MOD_*, WIN_KEY_*; the keyboard
  driver's TTY_RAW_KEYS for the desktop). WIN_VERSION stays 1 and struct win_info 20 bytes; -ENOSYS means a
  program goes on without the call. The desktop reads the registry (rootfs/apps/<name>.app, shell/guireg.c) for
  Apps > Programs, tiles, Files' Open and Open with; Print Screen (or SurfOS > Screenshot) saves the screen as a
  BMP through Save as; desktop.theme and pointer.speed are preferences in netcfg's table. Give a new call a
  scenario in test_win and the desktop's side one in test_guiclient or test_guidesk; build a program's window on
  gk.h and test it on the fake desktop, as every application does. gk.h's rules (11/09/26, kit's review): a key
  held down repeats the movement keys (arrows, Home, End, Page Up and Down) and acts once a press for the activation
  keys (Space and Enter, a box's keys, a shortcut unless its item has GK_ITEM_REPEAT); a descriptor watched with
  gk_watch() is level-triggered until gk_unwatch() or its close, so a program unwatches at read() == 0 (a pipe says
  POLLIN|POLLHUP while data is left and at its end alike); while a box is up the program's menus are grey and a
  choice made in the bar just before it opened is dropped (F14); a refused copy or cut is GK_EV_UNCOPIED, and a cut
  then deletes nothing; gk_set_text() says whether the widget holds the text as given. The fake desktop keeps 64
  unread events, as the kernel's queue does, and says on stderr when it loses any: a test reads (gk_next()) before
  it types more than that, and a long path is more on the Mac's TMPDIR.
* The shell (milestone M10): `init` starts `/initrd/bin/surfsh -l` on every console; the
  ring-0 shell is the recovery console (`≋?>`) and `shell=kernel` (`≋#>`). Kernel commands
  return CMD_OK, CMD_FAIL or CMD_USAGE (0, 1, 2) and also run inside a user process's
  system call (SYS_kcmd), so a new command prints on `curTask->con` (printf), never on
  `conActive`; keeps no state in statics that two consoles could use at once (or claims
  it for one run at a time, as heaptest and selftest do); asks its questions through `shell_ask()` (so a
  redirection does not swallow them); and returns rather than looping when its input
  ends. The prompt is drawn only by `shell/prompt.c`.
* Two profiles: without `profile=laptop` on the kernel command line (QEMU `-kernel`, the
  GRUB ISO) the boot must stay exactly as it was; `profile=laptop` (the USB image) is real
  UEFI hardware. Every hardware wait is bounded and a missing legacy device is a normal
  configuration, never a hang. The USB image is only ever built as a file: nothing in the
  build or the tests may write a disk device, a boot entry or firmware settings.
* Fix things the way the audit describes them and cite the audit ID (for example
  "A6", "T1") in the commit message; update `docs/CODE-AUDIT.md` when an item is closed.
* Console output goes through `kputch()` (so the serial mirror sees it); use
  `kprintf()` in the kernel and `printf()` in task code. 10/25/26: a kernel thread's `kprintf()`
  line comes out whole (it waits up to 100 ms for another writer's half line, then prints holding the
  console for the line: a task that writes there meanwhile waits for its end, 1 s at most): end a
  kernel thread's message with its newline in the same call.
* Memory (10/25/26, robustness B1): programs stop at the kernel's reserve, and the kernel heap promises its
  frames when it grows, so `kalloc()` returns NULL when memory is short, never a panic: every caller checks it.
  Frames have classes (`pmm_alloc_as()`, mm/pmm.h): `PMM_USER` for anything a program's memory takes, `PMM_KERNEL`
  (`pmm_alloc()`) otherwise; a kalloc() over 64 KB that grows the heap counts as `PMM_BULK` by itself. A process's
  memory goes when it ends (`task_exit()`, or the `uvmreap` thread after a kill on the spot); `memstat` shows the
  reserve and who was refused.
* The kernel never uses floating point (10/25/26): it is built with `-mno-80387 -mno-sse`,
  so a float in kernel code fails to link, and a #NM in ring 0 panics. The FPU is the
  programs': `kernel/fpu.c` keeps each process's registers and switches them on first use.
* Keep the 2004 file headers and style where you touch old code; new files use the
  same header block with the current date.
* Small commits, one topic each. Do not rewrite `master`.

## Debugging tips

* `tools/qemu-run.py --int-log file.log ...` records every interrupt and exception
  QEMU delivers (`-d int`); `grep "v=0d"` finds general protection faults.
* A killed task or a panic prints a symbolized backtrace; `build/O<level>/surfos.sym`
  is the sorted symbol table for anything else. `dmesg` in the shell shows the kernel log.
* Shell commands `crashdiv`, `crashgp`, `crashint` raise real exceptions on purpose; `crashstack`
  overflows its task's kernel stack and halts the machine (`crashstack near`: the trap frame check).
* The screen dump works even when the serial console does not.
* Scrollback (10/25/26): Shift+PgUp/PgDn/Home/End on F1-F4 on a framebuffer (kernel/console.c, keys caught in
  keyboard.c); VGA text mode has none, so `make test` never sees it: `test_pager` and qemu-usb's fullhd check it.
* `panic()`, `BUG_ON()`, `ASSERT()` are in `include/surfos/panic.h`; `irq_save()` /
  `irq_restore()` in `include/surfos/irq.h` for anything an ISR touches.
* Kernel APIs: `kthread_create()`/`task_exit()`/`task_wait()`/`sleep_ms()` (task.h),
  `wait_on()`/`wake_up()` (wait.h), `mutex_t`/`semaphore_t`/`event_t` (sync.h),
  `ktimer_start()` (ktimer.h), `kalloc()`/`kcalloc()`/`kfree()`/`kalloc_dma()`
  (mm/kalloc.h), `vmm_map()`/`pmm_alloc()` (mm/paging.h, mm/pmm.h). The scheduler
  runs only in trap context; never call `schedule()` directly.
* Shutting down (10/25/26, robustness, L20-L24): `reboot` and `poweroff` end the programs, write
  out and unmount the read-write volumes and then reset or switch off (ACPI S5), each step a
  `shutdown:` line on F1 (kernel/shutdown.c); `reboot -f` resets at once; `poweroff -n` says
  what poweroff would do (the programs, the mounts, the S5 values: the legacy profile reads ACPI
  then, quietly). Ctrl+Alt+Del starts the same (through init), again resets at once. In the
  smoke test, -no-reboot and -no-shutdown make both a pause: the monitor's `info status` says
  "paused (shutdown)". Anything new that must happen before the programs end goes through
  `shutdown_hook()` (the network manager may still write the stick then); nothing spawns once
  `shutdown_started()`, and the network manager mounts nothing once `shutdown_unmounting()`.
* Every kernel stack must be fully mapped: a page fault on the stack itself cannot push its
  frame. Since 10/25/26 (robustness, L16-L18) the stacks are 16 KB at the top of 32 KB slots
  (0x90000000-0x93FFFFFF, kernel/task.c) over unmapped guards: an overflow is a double fault,
  which a task gate takes to a stack of its own ("kernel stack overflow in 'name'", a
  backtrace, SYSTEM HALTED), and a trap frame within 1 KB of a stack's bottom halts the
  machine with "nearly full".
* `selftest` in the shell (shell/selftest.c) is where kernel-level tests go; add a
  check there and a line to `SMOKE` in tools/qemu-run.py for new features.
* On the laptop (or under OVMF): `bootinfo`, `drivers`, `cpuinfo`, `acpi`, `memstat` say
  what the firmware handed over and which console, timer and keyboard path was chosen.
  `lspci -v` gives every PCI function's ids, subsystem, power state, MSI/MSI-X and PCI
  Express link, `lspci bb:dd.f` one with its 256 bytes, and `wifiinfo` the Wi-Fi card
  (its driver: driver/wifi/, docs/WIFI-PLANNING.md). 10/25/26: `gfxinfo` counts the
  console's presents (batched by the `fbflush` thread, at most one per 20 ms while output
  pours in), and surfsh's `time cmd` says how long cmd took.
  Kernel command-line words for experiments: `timer=lapic`, `kbd=poll`, `kbd=irq`,
  `clock=pmtmr`, `clock=hpet`, `usb=off`, `font=8x16|12x24|16x32` (10/25/26, the console's font),
  `bootpanic` (10/25/26: a panic on purpose just before the timer starts, for the screen's test). `tools/qemu-usb.py --extra '-machine pit=off'` removes the PIT.
* Programs' windows (10/25/26): `wintest show`, `wdemo [hang | crash]` and `wcalc` in the desktop's Terminal, or
  from Apps > Run program... (`dmesg` then has `gui: started <name> (pid N)`; 10/26/26: Apps > Clock starts
  `wclock`, Apps > Character Map `wcharmap`, or brings its window back); `gfxinfo` gives the desktop's
  frame times. `GUIAPPS_ONLY=gui_apps_win python3 tools/qemu-usb.py --image ... --test --scenario guiapps` runs
  only their screen checks (its last one leaves the desktop and starts it again); `GUIAPPS_ONLY=gui_apps_web`
  only the web browser's (wundertow /usb1p1/web/one.html &, from the stick's pages). 11/09/26: each track of the
  desktop applications has a file of its own, `GUIAPPS_ONLY=gui_apps_<track>` (desk, kit, img, settings, sheet,
  code, paint, chat, games; 12/10/26 cc: Mines and greet built in the Terminal by SurfOS's own make and cc); Chat against a scripted IRC server is `--scenario guichat`, Settings against the
  simulated Wi-Fi `--scenario wsettings`, both in the default list.
* The network manager: `settings` says where the settings came from, `wifi saved` what is
  saved and in range, `ifconfig` the leases; `+NET:` lines in `dmesg` tell what it did at boot
  and after (the keeper's repeated tries are written only there). `settings=off` on the kernel
  command line reads nothing (GRUB has an entry), and `dhcplease=<s>` shortens every lease
  (tests). In the smoke test, the boot word `settingsdisk=<name>` gives a boot the owner's
  stick, kept from boot to boot; `wlansim off|on <ssid>` switches a simulated access point,
  and QEMU's monitor `set_link net0 off|on` bounces eth0's link.
* USB: `lsusb` lists the controller and every device with what drives it; `+USB:` lines in
  `dmesg` record plugging and errors. Endpoint 0 transfers are synchronous and belong to
  the usb thread (or boot); bulk/interrupt `done` callbacks run in the timer interrupt.
  QEMU's `device_del`/`device_add` on the monitor unplug and plug a USB device.
* Storage: `lsblk` (STATUS says why a device may not be changed), `fdisk <disk>` alone
  (only reads), `mount`, `df`, `lsblk -s` (blocks moved), `hexdump <dev> <block>`,
  `readbench`, `fsbench`; `+PART:` and `+FAT` lines in `dmesg`. A device that was unplugged
  leaves the list at once, so its name can be used again, but is never freed while anything
  refers to it (driver/bdev.c, `bdev_unregister()`); its mounts fail cleanly until `umount`.
  11/02/26: `fsck <dev>` checks a FAT volume on SurfOS without writing; `fsck -r` is refused (the
  command-line suite's fsck account says why). The storage scenario checks the sticks afterwards with macOS `fsck_msdos`
  (`hdiutil attach -nomount -readonly`) and `fsck.fat` (host or the devenv container).
  Storage milestone 1 (10/24/26, docs/CODE-AUDIT.md): the cache writes a device's blocks in the
  order FAT gives them (data, tables, entries, FSInfo: `bdirty_order()`), and FAT syncs between
  the steps that need the reverse (`fat_order_point()`) holding the volume's lock, which every
  FAT operation holds; a write out goes from a copy of a block (audit B12), so `fat_sync()` need
  not hold it: keep new code that frees or links clusters inside that rule, and add a scenario to
  `tests/host/test_fatfs.c` (its oracle checks the image after every write; `test_fatfs <name>`
  runs one, `FATFS_VERBOSE=1` says each check; `test_fatsave.c` holds x86's scenarios). A block whose write
  failed stays dirty (`bcache: write of ... failed`): `sync` tries again, `umount` gives it up and
  says how many.
* The shell: `shell=kernel` on the kernel command line gives the ring-0 shell on every
  console; a recovery console (`≋?>`) has a line from init saying why surfsh could not run.
  `ascii` takes UTF-8 out of TTY_CAPS (the ASCII prompt). `pagetest N|utf8|caps|alt` exercises
  the pager, the character set and the alternate screen, `kcmdtest` the kernel-command calls. The harnesses
  answer `--More--` with Space (`auto_more`), and `PROMPT` is a compiled pattern that
  matches every prompt state; a smoke step `@boot <words>` boots QEMU again with other
  kernel words (or `no-initrd`). 10/25/26: surfsh runs a program on PATH before a kernel
  command of the same name (`ls`, `cat`, `cp`, `df`, `hexdump`, `mkdir`, `mv`, `rm`,
  `rmdir`): `type NAME` says which one runs, `kernel NAME` runs the kernel's, and a smoke
  step that checks the kernel's output (`3 entries`, `bytes copied`) says `kernel ls`.
* Network connections and telnet: `nettest` (echo server and client, limits) and `ptytest`
  (pseudo-terminals, poll, detach, hangups) are in the initrd; `tcpka=<idle>,<interval>` on
  the kernel command line shortens keepalive; `tools/qemu-tcp.py --scenario <name>` runs
  one TCP scenario (`--verbose` prints every segment); the harness's `Telnet` client
  (tools/qemu-run.py) reaches guest port 23 through `q.ports['telnet']`; `telnetd status`
  and `dmesg` show the server's sessions and why each ended. The web server: `httpd serve`
  prints every request on its console (the background server logs only its start, stop and
  errors to `dmesg`); the `@httpd-*` checks reach it from the host through `q.ports['www']`
  (guest port 80) and `q.ports['www2']` (8080). QEMU's user network takes the connections to
  a forwarded port one at a time: of two made in the same instant, one is reset on the host
  before the guest sees it. Start test clients a little apart (a browser on the Mac pointed
  at a forwarded port hits this too: reload when a first load fails).
* Files to and from other computers (10/24/26): `ftpd serve` prints every command with its
  reply's code (passwords as `****`) and each transfer with its bytes; the background server
  logs its start, each session and its end to `dmesg`. The `@ftpd-*` checks use Python's
  ftplib through `q.ports['ftp']`, which takes a passive reply's address from its own
  connection; a client that trusts the address in PASV (Finder) needs `ftpd on -a 127.0.0.1`
  behind QEMU's user network, and its PORT is refused there (it names 127.0.0.1, not the
  10.0.2.2 the guest sees). `nc -v` says both ends and how a connection ended. `nettest
  halfclose <port>` and `nettest nowait <ip> <port>` exercise the half-close and the
  connection not waited for (`tools/qemu-tcp.py --scenario halfclose`, `--scenario nowait`).
  A server that prints on its console resets the pager first (`ttyctl(TTY_PAGE, 0)`): the
  user shell pages every command, and a server held at `--More--` answers nobody.
* mdns (10/25/26): `mdns` says what name it answers for and on which interfaces; `+MDNS:` lines in
  `dmesg` tell each probe's outcome, the name taken after a conflict, a tie lost, the conflict
  limit reached and the answering start. It looks only at the local link's messages (to the
  group, or to its address from the subnet) and takes a conflict only from port 5353.
  It never starts by itself (the boot stays as it was). Never start it in a test through QEMU's
  user network: libslirp passes a guest's multicast on through a socket of the host's, onto the
  host's own network. `tools/qemu-tcp.py --scenario mdns` plays the other hosts on the raw link
  (rawnet.py's `send_udp()`, `wait_udp()`), where nothing leaves the test.
* The development loop (docs/USB-BOOT.md section 13): `tools/devloop.py` drives the laptop from the Mac over
  telnet. `find`; `run <cmd>...` (output with escapes stripped, `--More--` answered; it refuses `reboot`, `poweroff`,
  `crashstack`, `mkfs`, `fdisk` changes and `telnetd off`); `log` (dmesg); `deploy` (the newest `surfos.bin` and `initrd.tar` under
  build/docker/build/O2 or O0, from `devenv/build-usb.sh`, pushed with `rx` onto the data stick's
  `/surfos-dev/`, then eject, reboot through GRUB's development entry, telnet again, `/initrd/etc/build-id`
  checked); `reboot`. The laptop (10.0.0.4) belongs to one track at a time, as the integrator assigns it; test
  against QEMU instead: `tools/qemu-usb.py --test --scenario devloop`, or devloop.py with `--host 127.0.0.1
  --port <forwarded telnet> --rx-port <a port forwarded to itself> --net none` against a guest you started
  (`tools/mkimage.py devstick` makes a data stick image). Never run `find` or a default `--net` from a test:
  it searches 10.0.0.0/24. On the laptop the boot stick is the 118 GB General USB Flash Disk (USB 346d:3281,
  GPT, SURFOSUSB, "boot drive: protected") and the data stick the 30 GB USB Disk 2.0 (346d:5678, lsblk model
  "VendorCo Product", MBR, one FAT32 LBA partition): only mounted, written in `/surfos-dev/` and ejected, never
  formatted. usb0 and usb1 swap between boots, so devloop.py takes the USB disk that lsblk does not call
  protected and whose first partition is FAT, never a name or a size. The laptop boots from USB first, so a
  `reboot` comes back to the boot stick's GRUB by itself. 10/17/26 (one stick, docs/USB-BOOT.md section 14):
  the owner's plan is to make the data stick itself bootable (`tools/stick.py install`) and use it alone; then
  lsblk shows its volume `boot drive: writable` (or `mounted (boot drive)`), GRUB's development entry ("from
  this stick") looks there first when the stick has `boot/ONE-STICK.txt`, and devloop.py deploys there first
  (it refuses `--stick` naming another disk, and a boot stick without the marker). Test it with
  `tools/qemu-usb.py --test --scenario onestick --scenario twosticks`. `tools/stick.py` writes only its own
  files on a mounted external FAT volume, never onto the flashed SURFOSUSB stick or over another system's boot
  files; never point it at a stick the owner has not named.
* Wi-Fi (docs/superpowers/plans/2026-10-09-wifi.md): `wifi up | down | scan | join <ssid> [bssid] | status |
  leave`, and since 10/17/26 `wifi save [ssid] | forget <ssid> | saved | connect` (shell/wifi.c, the network
  manager); a WPA2 password is asked with `shell_ask_secret()` (never echoed or kept) and turned into
  the PMK at once. The kernel word `wlansim` gives a simulated card with six access points (SurfSim, SurfSimWPA
  with the test passphrase in tools/qemu-run.py, a hidden one, WEP, WPA3-only, a flaky one) bridged onto eth0, so
  `dhcp wlan0` works in QEMU; the smoke test's `@boot wlansim net` and `@boot wlansim usbnet-later` blocks drive
  it. Never put a real Wi-Fi password in a file, a log or a test. The laptop's Intel card says each stage of a
  start in `+IWL:` lines (dmesg; `tools/devloop.py log`) and its state in `wifi status`'s driver line (frames
  sent and failed, data in, drops); a firmware error prints the firmware's error log, and each kind of
  notification the driver does not handle is logged once. QEMU has no Intel card: that code runs only on the
  laptop. A WPA2 join there needs the owner at the laptop to type the password; open networks (xfinitywifi)
  need nobody.
* The command-line tools (11/02/26, docs/superpowers/plans/2026-11-01-cli-suite.md): a tool replaces a file
  the user has only through `user/bin/saveutil.h` (a new file beside it, fsynced, renamed over), never by
  truncating it; a file it makes is O_EXCL and goes again if the tool fails. Every program, kernel command
  and surfsh builtin has a page in `rootfs/man/` (`tests/test_man.py` fails otherwise), in the brief's shape.
  A tool's logic sits apart from its system calls, so `tests/host/` compiles it; sanitizer runs are the Mac's
  clang only (a 32-bit sanitizer binary hangs in the Docker image). Paths from an archive, a patch or a server
  are never absolute and never contain `..`. Code is written from standards and papers, never from another
  program's source remembered; say where an idea came from. `fsck -r` stays refused until its repairs pass a
  review that finds no data loss, at the owner's word (the fsck account lists what that needs).
* The C toolchain (11/30/26, docs/superpowers/plans/2026-11-22-c-toolchain.md): a stage (`user/cc/cpp`, `cc1`, `as`,
  `ld`) never prints, exits, makes a system call or keeps a static a second run would meet; its memory goes through
  `tc_malloc()`, and every test ends with nothing allocated and refuses each allocation in turn: keep that for anything
  new. A change to a stage runs its host test and its oracle (`make unittest` in the devenv, where GCC and GNU's
  tools are), and the bootstrap must still give the same bytes twice; a kept digest or `.s` that moves is regenerated
  and said. Where the standard leaves something open the stage does as GCC does, measured, the measure kept as a
  test; the brief's "Decisions" section lists what was settled. The toolchain's code is written here from the
  standards and the formats' documents, never from another compiler's source. On the Mac, every run of a compiler,
  preprocessor, assembler, linker or make on generated or hostile input goes through `../06-gates/tools/capped.py` (beside the worktrees on the owner's Mac)
  (host clang processes started by tests once held 54 GB and hung the machine). `user/` has no inline assembly (cc
  refuses it): instructions go in a `.S` file, a system call the library lacks through `surf_syscall()`; a new user
  program must build under `make TC=surf` too (`make test-surf`), or be named with the six that stay GCC's and why.
  The kernel is GCC's. `cc` is also the host's cross compiler (`$(BUILD)/host/tc/cc`); it writes an output beside
  its name and renames it, and an output that is no regular file (`/dev/null`) where it is.
* User programs: system call numbers are in `include/surfos/syscall.h` (libsurf includes
  it through `user/libsurf/sysnum.h`); errors come back as negative POSIX `errno` values.
  The editor uses only `ttyctl(TTY_RAW)`, `ttyctl(TTY_GETSIZE)` and the ANSI subset that
  `include/surfos/tty.h` lists; `rawkeys` and `ansi` in the shell show both sides. 10/25/26:
  raw mode sends keys with Shift, Alt and Ctrl as xterm does (tty.h); the harnesses type them
  as `<ctrl-left>`, `<shift-tab>`, `<alt-x>`, `<ctrl-spc>`, `<alt-ret>`.

## Undertow validation

The browser and its dependencies are described in `docs/UNDERTOW.md`. Changes must
retain TLS verification, the production/test-root boundary, the 2048 link/anchor
limits and separate 1 MiB string budget. Run `make unittest` and `make test-web` at
O0/O2, plus the normal smoke/Files and USB tests. Public interoperability is a
separate online check (`tools/qemu-web.py --public`), never a deterministic CI gate.
On the Undertow worktree use `SURFOS_VOLUME=surfos-undertow-build` for every Docker
build, and keep O0/O2 exports separate because `build/images` is shared by levels.

The browser in a window (`user/wundertow/`, `wundertow`, 10/25/26) uses Undertow's
network, TLS and settings, and its HTML scanner (`user/undertow/html_scan.c`): a change
there keeps Undertow's text byte-identical (test_undertow_html) and the window's trees
(test_wundertow_doc), and runs test-web too. Its pages can be looked at anywhere with
`wundertow --layout ADDRESS` and `wundertow --render ADDRESS FILE.bmp` (the Image Viewer
opens it), and on the host with `test_wundertow_layout --render FILE OUT.ppm [WIDTH]`;
its window on the screen is test-usb's guiapps (`tools/gui_apps_web.py`).
Layout and painting are integer-only (written when programs with windows had to be). A style sheet is as
hostile as a page: css.c keeps its limits (docs/UNDERTOW.md "Style sheets"), checks every
allocation, keeps no string of a sheet and never follows url(); test_wundertow_css has a sheet cut
at every byte. No sheet ever loads a file: sheets.c keeps @import from one, on a file page too. Text is measured through font.h only: `wf_width()` for a page's runs, which are
proportional, and cells (`wf_count() * WF_W`) for the chrome and fields, which are not. When
driver/font*.c change, run tools/fontmetrics.py (test_wundertow_layout checks its table).

11/1/26 (milestone 2): the window never waits and never parses a server's bytes itself but its HTML: a helper
(`wundertow --helper`, `user/wundertow/loader.h`) loads each page and picture, and what it sends down its pipe is read as
hostile, since its process has parsed a server's. A process killed by a fault keeps its descriptors until its parent
collects it, so `ld_reap()` looks while any helper runs: keep that. Picture decoders (`image*.c`) take hostile bytes: sizes in
64 bits, memory bounded before it is asked for, every allocation checked, a whole picture or none; a new format gets a
family in `tools/wundertow-images.py`, and `test_wundertow_image` cuts and damages every file. What a page loads for itself
goes through `may_load()` in browser.c: an https page nothing over http, an http(s) page no file. Forms (`form.h`): only a
person's key or click calls `fm_submit()`, a POST or a password form is never sent, a form a limit touched neither, and
`fm_forget()` empties password fields when a page is left. `GUIAPPS_ONLY=gui_apps_web` runs the browser's offline checks,
`--scenario guiweb` those with a server.
11/02/26 (milestones 2 and 3 together): when its sheets have come, sheets.c's `restyle()` gives a page a new document. What
the window keeps against a document goes over in browser.c's `wb_restyled()`, by what it is (an address, a control's kind
and name, a place in the page's bytes: doc.h's `src`), never by its number: anything new kept against a document goes there
too. What `display: none` hides has no box but is still its form's, so a page's forms do not depend on its CSS: keep that.
