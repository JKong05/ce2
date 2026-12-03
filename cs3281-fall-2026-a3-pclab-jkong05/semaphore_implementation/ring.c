/*
 *
 *  Producer-Consumer Lab
 *
 *  Copyright (c) 2022 Peter A. Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi, Vanderbilt University
 *  Adapted for CS 3281 (Vanderbilt).
 *
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "atomics.h"
#include "config.h"
#include "ring.h"


ring_t* ring_create(uint32_t size) {
  ring_t* ring = (ring_t*)malloc(sizeof(ring_t));

  if (!ring) {
    ERROR("Cannot allocate ring\n");
    return NULL;
  }

  memset(ring, 0, sizeof(ring_t));

  ring->elements = (void**)malloc(size * sizeof(void*));

  if (!ring->elements) {
    ERROR("Cannot allocate ring elements\n");
    free(ring);
    return NULL;
  }

  memset(ring->elements, 0, size * sizeof(void*));

  ring->size = size;
  ring->head = 0;
  ring->tail = 0;

  DEBUG("ring created at %p with %u slots at %p\n", ring, size, ring->elements);

  // WRITE ME!
  //
  // any synchronization state would be initialized here

  if (sem_init(&ring->mutex, 0, 1) != 0) {
    ERROR("Cannot initialize mutex semaphore\n");

    free(ring->elements);
    free(ring);

    return NULL;
  }

  if (sem_init(&ring->slots_available, 0, size) != 0) {
    ERROR("Cannot initialize slots_available semaphore\n");

    sem_destroy(&ring->mutex);
    free(ring->elements);
    free(ring);

    return NULL;
  }

  if (sem_init(&ring->items_available, 0, 0) != 0) {
    ERROR("Cannot initialize items_available semaphore\n");

    sem_destroy(&ring->slots_available);
    sem_destroy(&ring->mutex);

    free(ring->elements);
    free(ring);

    return NULL;
  }

  return ring;
}

void ring_destroy(ring_t* ring) {
  DEBUG("ring destroyed at %p\n", ring);

  // WRITE ME!
  //
  // any synchronization state would be cleaned up here

  sem_destroy(&ring->items_available);
  sem_destroy(&ring->slots_available);
  sem_destroy(&ring->mutex);

  free(ring->elements);
  free(ring);
}


// Helper Functions

// // NOTE: no lock protects this; two threads can run it at the same time
// static bool can_push(ring_t* ring) {
//   return (ring->head - ring->tail) < ring->size;
// }

// // NOTE: no lock protects this; two threads can run it at the same time
// static bool can_pull(ring_t* ring) {
//   return ring->tail < ring->head;
// }


// Producer Side

// NOTE: no lock protects this; two threads can run it at the same time
int ring_push(ring_t* ring, void* data) {
  // WRITE ME!
  //
  // THIS IS WRONG WHEN MORE THAN ONE THREAD USES THE RING
  // YOU NEED TO FIX IT
  //
  // It also does not wait: if the ring is full it overwrites the
  // oldest item that has not been pulled yet.

  DEBUG("starting push of data %p to ring %p\n", data, ring);

  sem_wait(&ring->slots_available);
  sem_wait(&ring->mutex);

  ring->elements[ring->head % ring->size] = data;
  ring->head++;

  sem_post(&ring->mutex);
  sem_post(&ring->items_available);

  DEBUG("push done\n");

  return 0;
}


// Consumer Side

// NOTE: no lock protects this; two threads can run it at the same time
int ring_pull(ring_t* ring, void** data) {
  // WRITE ME!
  //
  // THIS IS WRONG WHEN MORE THAN ONE THREAD USES THE RING
  // YOU NEED TO FIX IT
  //
  // It also does not wait: if the ring is empty it returns whatever
  // old value is in the slot.

  DEBUG("starting pull from ring %p\n", ring);

  sem_wait(&ring->items_available);
  sem_wait(&ring->mutex);

  *data = ring->elements[ring->tail % ring->size];
  ring->tail++;

  sem_post(&ring->mutex);
  sem_post(&ring->slots_available);

  DEBUG("pulled data %p\n", *data);

  return 0;
}
