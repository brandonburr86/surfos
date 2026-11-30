/*
SurfOS C toolchain: the files of ld, ar and nm
----------------------
File: ldio.h    Date: 11/22/26
----------------------
The three programs' mains read a file whole (tc_load_file()) and write one here, and nothing else
of theirs touches a file: the linker, the archives and the listings are libraries without a
system call.

A file is written the way every SurfOS tool replaces one (user/bin/saveutil.h): the new bytes go
into a new file beside it, which is fsynced and renamed over it, so a link that fails, a full
disk or a pulled stick leaves the last good program or library as it was, and nothing ever runs
half a program.

The same source is the host tool (the Makefile's $(BUILD)/host/tc/ld, ar and nm, built with
-DTC_HOST), where saveutil.h does not build: it reads SurfOS's struct stat. There the new file
beside the old one is made with plain POSIX calls and renamed likewise, and a program gets the
mode a program has, so that a Linux host can run what ld linked for it.
*/

#ifndef _LDIO_H
#define _LDIO_H

#include "../tc.h"

/* path's bytes onto b: 0, or -1 with the reason said as "tool: path: why" */
int io_load(const char *tool, const char *path, struct tc_buf *b, size_t limit);
/* The file path becomes these bytes, or stays as it was: 0, or -1 (said). program: one to run. */
int io_save(const char *tool, const char *path, const char *data, size_t len, int program);
/* all of standard output's bytes: 0, or -1 (said) */
int io_stdout(const char *tool, const char *data, size_t len);

#endif
