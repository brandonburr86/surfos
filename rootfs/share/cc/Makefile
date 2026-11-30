# Builds hello from hello.c with SurfOS's own make and cc: copy this folder to a disk, then
# run make in the copy (/initrd cannot be written). make clean takes away what it built.
CC = cc
CFLAGS =

hello: hello.o
	$(CC) -o hello hello.o

hello.o: hello.c
	$(CC) $(CFLAGS) -c hello.c

clean:
	rm -f hello hello.o

.PHONY: clean
