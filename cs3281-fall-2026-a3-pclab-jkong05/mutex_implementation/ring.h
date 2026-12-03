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

#include <stdint.h>
#include <pthread.h>

#include "atomics.h"

// A ring: a fixed-size first-in, first-out queue of void pointers.
//
// Any pointer value is a valid item, including NULL. Do not use NULL (or
// any other value) in a slot to mean "empty": head and tail say which
// slots are full.
//
// head and tail only increase. A push writes elements[head % size] and a
// pull reads elements[tail % size]. So head - tail is the number of items
// in the ring right now.
typedef struct _ring {
  uint64_t size;     // number of slots in the ring
  uint64_t head;     // where the next push goes
  uint64_t tail;     // where the next pull comes from

  //
  // WRITE ME!
  //
  // synchronization variables (e.g. locks) would go here
  pthread_mutex_t mutex;  
  pthread_cond_t  not_full; 
  pthread_cond_t  not_empty;

  void** elements;   // the slots; each holds one void*
} ring_t;


// create a ring with the given number of slots (at least 1)
// returns NULL on failure
ring_t* ring_create(uint32_t size);

void ring_destroy(ring_t* ring);


// Producer Side

// put one item into the ring; if the ring is full, wait until there is room
// returns 0 on success, negative on error
int ring_push(ring_t* ring, void* data);


// Consumer Side

// take the oldest item out of the ring; if the ring is empty, wait for one
// returns 0 on success, negative on error
// the item is stored where the 2nd parameter points
int ring_pull(ring_t* ring, void** data);
