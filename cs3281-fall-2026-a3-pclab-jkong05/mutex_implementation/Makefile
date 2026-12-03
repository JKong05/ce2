#
#  Producer-Consumer Lab
#
#  Copyright (c) 2022 Peter A. Dinda, Branden Ghena
#  Copyright (c) 2026 Mohammad Kavousi, Vanderbilt University
#  Adapted for CS 3281 (Vanderbilt).
#
#  Warning: This file will be overwritten before grading.
#

# -g: debug info for gdb. No -O, so your code runs exactly as written.
CC = gcc -Wall -g -pthread

all: harness

harness: harness.o ring.o atomics.o
	$(CC) harness.o ring.o atomics.o -o harness

harness.o: harness.c config.h
	$(CC) -c harness.c

ring.o : ring.c ring.h atomics.h config.h
	$(CC) -c ring.c

atomics.o : atomics.c atomics.h config.h
	$(CC) -c atomics.c

clean:
	rm -f *.o harness
