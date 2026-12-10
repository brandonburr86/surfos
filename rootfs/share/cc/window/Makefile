# Builds greet, a program with a window, from greet.c with SurfOS's own make and cc: copy this
# folder to a disk, then run make in the copy (/initrd cannot be written). Start ./greet from the
# desktop's Terminal. make clean takes away what it built.
CC = cc
CFLAGS =

greet: greet.o
	$(CC) -o greet greet.o

greet.o: greet.c
	$(CC) $(CFLAGS) -c greet.c

clean:
	rm -f greet greet.o

.PHONY: clean
