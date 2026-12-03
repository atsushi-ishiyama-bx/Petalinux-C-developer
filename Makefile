CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all clean test

all: PixCopyProc

PixCopyProc: pixcopyproc.o
	$(CC) $(CFLAGS) -o $@ $^

pixcopyproc.o: pixcopyproc.c pixcopyproc.h
	$(CC) $(CFLAGS) -c -o $@ $<

test: pixcopyproc_test
	./pixcopyproc_test

pixcopyproc_test: pixcopyproc.c pixcopyproc.h pixcopyproc_test.c
	$(CC) $(CFLAGS) -Dmain=pixcopyproc_application_main -c pixcopyproc.c -o pixcopyproc_core.o
	$(CC) $(CFLAGS) pixcopyproc_core.o pixcopyproc_test.c -o $@

clean:
	rm -f PixCopyProc pixcopyproc.o pixcopyproc_core.o pixcopyproc_test
