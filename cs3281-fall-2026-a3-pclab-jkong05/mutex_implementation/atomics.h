/*
 *
 *  Producer-Consumer Lab
 *
 *  Copyright (c) 2022 Peter A. Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi, Vanderbilt University
 *  Adapted for CS 3281 (Vanderbilt).
 *
 */

#pragma once

/*
 * Atomic operations for building your own lock. Use them like functions.
 *
 * Each one is a single indivisible step on memory: no other thread can
 * get in between its read and its write, and neither the compiler nor the
 * CPU reorders it with respect to your other loads and stores. The
 * compiler turns each one into the matching hardware instruction.
 *
 * They work on ordinary integer variables (int, uint64_t, ...). Pass a
 * pointer to the variable.
 */

// atomically load the value at srcptr
#define atomic_load(srcptr)          __atomic_load_n(srcptr, __ATOMIC_SEQ_CST)

// atomically store value to destptr
#define atomic_store(destptr, value) __atomic_store_n(destptr, value, __ATOMIC_SEQ_CST)

// atomically write newval to *destptr and return the OLD value
// (this is the "atomic exchange" of lecture; x86 calls it xchg)
#define atomic_exchange(destptr, newval) __atomic_exchange_n(destptr, newval, __ATOMIC_SEQ_CST)

// atomically: if *destptr == oldval then set *destptr = newval and return true,
// otherwise leave it alone and return false
#define atomic_compare_and_swap(destptr, oldval, newval) __sync_bool_compare_and_swap(destptr, oldval, newval)

// atomically add incr to *destptr and return the OLD value
#define atomic_fetch_and_add(destptr, incr) __sync_fetch_and_add(destptr, incr)


//
// Your spinlock. The flag is 0 when the lock is free and 1 when it is held.
// Implement the three functions in atomics.c.
//
typedef struct {
  int flag;
} spinlock_t;

void spinlock_init(spinlock_t* lock);    // the lock starts out free
void spinlock_lock(spinlock_t* lock);    // wait until the lock is free, then take it
void spinlock_unlock(spinlock_t* lock);  // give the lock back
