/*
 *
 *  Producer-Consumer Lab
 *
 *  Copyright (c) 2022 Peter A. Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi, Vanderbilt University
 *  Adapted for CS 3281 (Vanderbilt).
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "atomics.h"
#include "config.h"

//
// Your spinlock (declared in atomics.h).
//
// Only the spinlock implementation uses this file. In the mutex and
// semaphore implementations it is not used; leave it alone there.
//

// Until you write them, these three stop the program with a message, so
// that a ring that calls them by mistake cannot hang quietly.

void spinlock_init(spinlock_t* lock) {
  // // WRITE ME!
  // ERROR("spinlock_init is not implemented in this directory\n");
  // exit(1);

  lock->flag = 0;
}

void spinlock_lock(spinlock_t* lock) {
  // // WRITE ME!
  // ERROR("spinlock_lock is not implemented in this directory\n");
  // exit(1);
  while (atomic_exchange(&lock->flag, 1) == 1) {}
}

void spinlock_unlock(spinlock_t* lock) {
  // // WRITE ME!
  // ERROR("spinlock_unlock is not implemented in this directory\n");
  // exit(1);
  atomic_store(&lock->flag, 0);
}
