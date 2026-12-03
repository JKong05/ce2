/*
 *  Queueing/Scheduling Lab
 *
 *  Copyright (c) 2022 Peter Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi
 *
 *  Original Queuesim tool is Copyright (c) 2005 Peter Dinda
 */
#pragma once

#include <stdbool.h>
#include <stdio.h>

#include "list.h"


// forward declaration to avoid header dependency
typedef struct sim_event sim_event_t;


// nothing in this struct may be modified by schedulers
typedef struct sim_event_queue {
  // current point in time that the event queue has reached
  double curtime;

  // Will be maintained in sorted order (O(n) insert, O(1) remove)
  // Events with equal timestamps stay in the order they were posted, so
  // the arrivals loaded from a workload file come before any JOB_DONE or
  // TIMER event a scheduler later posts for the same instant.
  // A much smarter structure would be priority heap (O(lg n) insert, O(1) remove)
  struct list_head list;

} sim_event_queue_t;


// initialize the event queue
void sim_event_queue_init(sim_event_queue_t* eq);

// place an event into the queue for the first time
// the queue now owns the event (state SIM_EVENT_PENDING)
void sim_event_queue_post(sim_event_queue_t* eq, sim_event_t* e);

// change an event that is already in the queue (for example, timestamp change)
void sim_event_queue_update(sim_event_queue_t* eq, sim_event_t* e);

// unlink a pending event from the queue WITHOUT freeing it
// the caller now owns the event and must re-post it or destroy it
void sim_event_queue_delete(sim_event_queue_t* eq, sim_event_t* e);

// remove a pending event from the queue and free it
// this is how a scheduler discards an event it no longer wants
// (for example, the JOB_DONE event of a job that is being preempted)
// the pointer must not be used afterwards
// it is an error to cancel the event that is currently executing
void sim_event_queue_cancel(sim_event_queue_t* eq, sim_event_t* e);

// true if any job/task arrival event with timestamp <= time is still
// waiting in the queue (used by sim_context_arrivals_pending_now())
bool sim_event_queue_has_arrival_at(sim_event_queue_t* eq, double time);

// print the entire event queue
void sim_event_queue_print(sim_event_queue_t* eq, FILE* dest);

// return earliest event in the queue (called by the main loop; the event
// is unlinked and its state becomes SIM_EVENT_EXECUTING)
sim_event_t* sim_event_queue_get_earliest_event(sim_event_queue_t* eq);
