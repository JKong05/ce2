/*
 *
 *  Producer-Consumer Lab
 *
 *  Copyright (c) 2022 Peter A. Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi, Vanderbilt University
 *  Adapted for CS 3281 (Vanderbilt): threads only, correctness only.
 *
 *  Warning: This file will be overwritten before grading.
 */

#define _POSIX_C_SOURCE 200809L   // pthread barriers, even under -std=c11

#include <pthread.h>   // pthread api
#include <sched.h>     // sched_yield
#include <sys/time.h>  // gettimeofday
#include <unistd.h>    // getopt

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

// The harness only needs the ring's interface, not its layout, so it
// declares that interface here instead of including ring.h. Nothing you
// put in ring.h or atomics.h changes how the harness behaves: it talks to
// your code only through these four functions.
typedef struct _ring ring_t;
ring_t* ring_create(uint32_t size);
void    ring_destroy(ring_t* ring);
int     ring_push(ring_t* ring, void* data);
int     ring_pull(ring_t* ring, void** data);


// Every item pushed is a distinct 64-bit value: a tag in the high 32 bits
// and a sequence number in the low 32 bits. Producer p (counting from 0)
// tags its items p+1, so no item is ever 0 (NULL). The terminal items that
// tell consumers to stop use the tag 0xFFFFFFFF and are numbered too.
// Because nothing is ever pushed twice, a lost item and a duplicated item
// cannot cancel out in the checksum.
#define TERMINAL_TAG     0xFFFFFFFFULL
#define TAG(gen)         ((uint64_t)(gen) >> 32)
#define SEQ(gen)         ((uint64_t)(gen) & 0xFFFFFFFFULL)
#define IS_TERMINAL(gen) (TAG(gen) == TERMINAL_TAG)

static void* make_item(uint64_t producer, uint64_t seq) {
  return (void*)(((producer + 1) << 32) + seq);
}

static void* make_terminal(uint64_t k) {
  return (void*)((TERMINAL_TAG << 32) + k);
}

// Atomic add and load for the end-of-run totals. The harness deliberately
// does not use atomics.h, which is yours to change.
#define harness_atomic_add(ptr, v) __atomic_fetch_add(ptr, v, __ATOMIC_SEQ_CST)
#define harness_atomic_load(ptr)   __atomic_load_n(ptr, __ATOMIC_SEQ_CST)


static pthread_barrier_t barrier;

static uint64_t num_threads;
static uint64_t num_producers;
static uint64_t num_consumers;
static uint64_t num_ops;

// in order to match up with gdb:
// tid[0] => nothing
// tid[1] => main
// tid[2] => 1st producer thread
#define THREAD_OFFSET 2
static pthread_t* tid;   // array of thread ids

static ring_t* ring;

static struct timeval start;
static struct timeval end;

// What the producers pushed and what the consumers pulled.
// Each thread accumulates locally and adds its totals in at the end,
// so these are not a source of contention during the run.
static uint64_t producer_checksum;
static uint64_t producer_count;
static uint64_t producers_complete;
static uint64_t consumer_checksum;
static uint64_t consumer_count;
static uint64_t order_violations;


// Helper function to find a thread's number for debugging output
// The main thread is number 1, then worker threads are numbered from there
uint64_t find_my_thread() {
  pthread_t me = pthread_self();

  if (!tid) {
    return 1;
  }

  for (uint64_t i = 0; i < (num_threads + THREAD_OFFSET); i++) {
    if (me == tid[i]) {
      return i;
    }
  }
  return -1;
}


static void thread_producer(uint64_t which) {
  DEBUG("producer %lu\n", which);

  // the items are spread roughly evenly across the producers
  uint64_t mypart = (num_ops / num_producers) + (which < (num_ops % num_producers));
  // each consumer needs exactly one terminal item; those are spread across
  // the producers too. Producer p pushes the terminals numbered p, p+P, p+2P, ...
  // so that every terminal is a distinct value.
  uint64_t mypartterminals = (num_consumers / num_producers) + (which < (num_consumers % num_producers));
  uint64_t local_checksum  = 0;
  uint64_t local_count     = 0;

  // wait for all producers and consumers to be ready
  pthread_barrier_wait(&barrier);

  if (which == 0) { // first producer does timing
    gettimeofday(&start, 0);
  }

  for (uint64_t i = 0; i < mypart; i++) {
    uint64_t gen = (uint64_t)make_item(which, i);
    DEBUG("producer %lu will try to push item %016lx\n", which, gen);
    if (ring_push(ring, (void*)gen)) {
      ERROR("producer %lu failed to push item %016lx...\n", which, gen);
    } else {
      DEBUG("producer %lu pushed %016lx\n", which, gen);
    }
    local_checksum += gen;
    local_count++;
  }

  // precompute effects of pushing the terminal values
  for (uint64_t i = 0; i < mypartterminals; i++) {
    local_checksum += (uint64_t)make_terminal(which + i * num_producers);
    local_count++;
  }

  harness_atomic_add(&producer_checksum, local_checksum);
  harness_atomic_add(&producer_count, local_count);

  harness_atomic_add(&producers_complete, 1);
  if ((num_producers > num_consumers) && mypartterminals) {
    // in this case, we might place terminals before some other producer
    // is actually done, which could cause the consumers to quit early
    // so instead we will wait until all producers are done
    while (harness_atomic_load(&producers_complete) < num_producers) {
      sched_yield();
    }
  }

  // actually push the terminals
  for (uint64_t i = 0; i < mypartterminals; i++) {
    uint64_t gen = (uint64_t)make_terminal(which + i * num_producers);
    if (ring_push(ring, (void*)gen)) { // Dalek-style
      ERROR("producer %lu failed to push stop item\n", which);
    } else {
      DEBUG("producer %lu pushed stop item %016lx\n", which, gen);
    }
  }

  // wait again for everyone
  pthread_barrier_wait(&barrier);

  if (which == 0) { // first producer does timing
    gettimeofday(&end, 0);
  }
}

static void thread_consumer(uint64_t which) {
  DEBUG("consumer %lu\n", which);

  // For the FIFO check: the smallest sequence number we may still see from
  // each producer. Items from one producer are pushed in increasing order
  // and the ring is FIFO, so each consumer must see them in increasing
  // order too (other consumers may take some in between, which is fine).
  uint64_t* next_seq = (uint64_t*)malloc(num_producers * sizeof(uint64_t));
  if (!next_seq) {
    ERROR("Cannot allocate\n");
    exit(-1);
  }
  memset(next_seq, 0, num_producers * sizeof(uint64_t));

  // wait for all producers and consumers to be ready
  pthread_barrier_wait(&barrier);

  uint64_t gen              = 0;
  uint64_t local_checksum   = 0;
  uint64_t local_count      = 0;
  uint64_t local_violations = 0;

  do {
    void* item = NULL;
    DEBUG("consumer %lu will try to pull item\n", which);
    if (ring_pull(ring, &item)) {
      ERROR("consumer %lu failed to pull item\n", which);
    } else {
      DEBUG("consumer %lu pulled item %p\n", which, item);
    }
    gen = (uint64_t)item;
    local_checksum += gen;
    local_count++;
    if (!IS_TERMINAL(gen)) {
      uint64_t p = TAG(gen) - 1;
      if (TAG(gen) == 0 || p >= num_producers) {
        // not something any producer ever pushed
        local_violations++;
      } else if (SEQ(gen) < next_seq[p]) {
        // older than something we already pulled from this producer
        local_violations++;
      } else {
        next_seq[p] = SEQ(gen) + 1;
      }
    }
  } while (!IS_TERMINAL(gen));

  DEBUG("consumer %lu pulled stop item\n", which);

  harness_atomic_add(&consumer_checksum, local_checksum);
  harness_atomic_add(&consumer_count, local_count);
  harness_atomic_add(&order_violations, local_violations);

  free(next_seq);

  pthread_barrier_wait(&barrier);
}


static void* worker(void* arg) {
  long myid = (long)arg;

  DEBUG("Hello from thread %ld\n", myid);

  myid -= THREAD_OFFSET; // eliminate offset so we can compute producer 0.., instead of 2..

  if (myid < num_producers) {
    thread_producer(myid);
  } else {
    thread_consumer(myid - num_producers);
  }

  DEBUG("Thread done and now exiting\n");

  pthread_exit(NULL); // finish - no return value
}


// a complete, non-negative decimal number, or failure
static int parse_num(const char* s, uint64_t* out) {
  char* end = NULL;
  errno = 0;
  unsigned long long v = strtoull(s, &end, 10);
  if (errno || end == s || *end != '\0' || s[0] == '-') {
    return -1;
  }
  *out = (uint64_t)v;
  return 0;
}

static void usage() {
  fprintf(stderr, "usage: harness [-h] nump numc size numo\n");
  fprintf(stderr, "  Execute a producer-consumer system\n");
  fprintf(stderr, "    nump  = number of producer threads (at least 1)\n");
  fprintf(stderr, "    numc  = number of consumer threads (at least 1)\n");
  fprintf(stderr, "    size  = number of slots in the ring (at least 1)\n");
  fprintf(stderr, "    numo  = total number of items to produce and consume\n");
  fprintf(stderr, "            (they are roughly evenly spread across threads)\n");
  fprintf(stderr, "    -h    = help (this message)\n");
}

int main(int argc, char* argv[]) {
  int opt;

  while ((opt = getopt(argc, argv, "h")) != -1) {
    switch (opt) {
      case 'h':
        usage();
        return 0;
      default:
        usage();
        return -1;
    }
  }

  if ((argc - optind) != 4) {
    usage();
    return -1;
  }

  uint64_t ring_size_arg;
  if (parse_num(argv[optind], &num_producers) || parse_num(argv[optind + 1], &num_consumers) ||
      parse_num(argv[optind + 2], &ring_size_arg) || parse_num(argv[optind + 3], &num_ops)) {
    ERROR("all four arguments must be non-negative whole numbers\n");
    usage();
    return -1;
  }
  num_threads = num_producers + num_consumers;

  if (num_producers < 1 || num_consumers < 1 || ring_size_arg < 1 || ring_size_arg > 0xFFFFFFFFULL ||
      num_producers > 0xFFFFFFF0ULL || num_ops > 0xFFFFFFFFULL) {
    ERROR("need at least one producer, one consumer, and one ring slot (and sane sizes)\n");
    usage();
    return -1;
  }
  uint32_t ring_size = (uint32_t)ring_size_arg;

  ring = ring_create(ring_size);

  if (!ring) {
    ERROR("Failed to create ring\n");
    return -1;
  }

  tid = (pthread_t*)malloc(sizeof(pthread_t) * (num_threads + THREAD_OFFSET));

  if (!tid) {
    ERROR("Cannot allocate tids\n");
    return -1;
  }

  memset(tid, 0, sizeof(pthread_t) * (num_threads + THREAD_OFFSET));

  tid[0] = -1;
  tid[1] = pthread_self();

  if (pthread_barrier_init(&barrier, NULL, num_threads)) {
    ERROR("Failed to allocate barrier\n");
    return -1;
  }

  INFO("Starting %lu software threads (%lu producers, %lu consumers)\n", num_threads, num_producers, num_consumers);

  for (uint64_t i = THREAD_OFFSET; i < (num_threads + THREAD_OFFSET); i++) {
    long rc = pthread_create(&(tid[i]), // thread id gets put here
                             NULL,      // use default attributes
                             worker,    // thread will begin in this function
                             (void*)i   // we'll give it i as the argument
                             );
    if (rc == 0) {
      DEBUG("Started thread %lu\n", i);
    } else {
      ERROR("Failed to start thread %lu\n", i);
      return -1;
    }
  }

  DEBUG("Finished starting threads\n");

  DEBUG("Now joining\n");

  for (uint64_t i = THREAD_OFFSET; i < (num_threads + THREAD_OFFSET); i++) {
    DEBUG("Joining with %lu\n", i);
    long rc = pthread_join(tid[i], NULL);
    if (rc != 0) {
      ERROR("Failed to join with %lu!\n", i);
      return -1;
    } else {
      DEBUG("Done joining with %lu\n", i);
    }
  }

  DEBUG("Producer checksum: %016lx\n", producer_checksum);
  DEBUG("Consumer checksum: %016lx\n", consumer_checksum);

  int failed = 0;

  if (producer_count != consumer_count) {
    printf("FAIL:  the number of items pulled is not the number pushed\n");
    failed = 1;
  } else {
    printf("PASS:  the number of items pulled equals the number pushed\n");
  }

  if (producer_checksum != consumer_checksum) {
    printf("FAIL:  the sum of the items pulled is not the sum of the items pushed\n");
    failed = 1;
  } else {
    printf("PASS:  the sum of the items pulled equals the sum of the items pushed\n");
  }

  if (order_violations != 0) {
    printf("FAIL:  %lu items came out in the wrong order or were never pushed\n", order_violations);
    failed = 1;
  } else {
    printf("PASS:  every consumer got items in the order they were pushed\n");
  }

  double dur = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

  printf("Producers:                     %lu\n", num_producers);
  printf("Consumers:                     %lu\n", num_consumers);
  printf("Ring size:                     %u\n", ring_size);
  printf("Consumed:                      %lu elements (%lu items + %lu stop items)\n",
         consumer_count, consumer_count - num_consumers, num_consumers);
  printf("Duration:                      %lf seconds\n", dur);

  pthread_barrier_destroy(&barrier);

  ring_destroy(ring);

  INFO("Done!\n");

  free(tid);

  // exit status 1 if any check failed, so scripts can tell
  return failed;
}
