# Producer-Consumer Lab
Copyright (c) 2022 Peter Dinda, Branden Ghena. Adapted for CS 3281 (Vanderbilt).

The purpose of this lab is to introduce you to the challenges of making a
shared data structure correct in the presence of concurrency. You will take
a ring buffer that has no synchronization at all and make it correct three
times, with three different tools:

 * a **spinlock** that you build yourself from hardware atomic operations
 * a **pthread mutex** together with **condition variables**
 * **POSIX semaphores**

The data structure is a producer-consumer queue implemented as a ring (an
array where the last slot is followed by the first slot again). The test
program, `harness`, runs any number of producer threads and consumer
threads against one ring and checks, at the end, that every item pushed was
pulled exactly once, and in the order it was pushed.

Test your implementation by running `./harness`. Run `./harness -h` to see
the options. Read the lab handout (posted with the assignment) for the full
description of the tasks.

## Files

The three implementation directories contain copies of the exact same
starter code. Each directory is self-contained:

 * `atomics.[ch]` - atomic primitives, and the home of your spinlock (spinlock directory only)
 * `ring.h`       - the ring interface for the producer-consumer problem
 * `ring.c`       - implementation of the ring *without* concurrency control
 * `harness.c`    - the test program
 * `config.h`     - configuration, debug macros
 * `Makefile`     - build rules

At the top level, `runtests.sh` runs the handout's tests against one
implementation with debugging off: `./runtests.sh spinlock`.

Be aware that we will overwrite `harness.c`, `config.h`, and `Makefile` with
their default versions before grading your code. We will also disable debug
prints in `config.h` (`#define DEBUG_OUTPUT 0`). Make sure that all of
your modifications are in `atomics.[ch]` and `ring.[ch]` and that the code
runs with the original `harness.c`.

Keep a `STATUS` file at the top of the repo (next to this README) that
says what works and what does not. Make sure it includes your name.
