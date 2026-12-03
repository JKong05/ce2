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
#include <stdint.h>
#include <stdio.h>

#include "context.h"
#include "job.h"
#include "list.h"


// forward declarations to avoid header dependency
typedef struct sim_context sim_context_t;
typedef struct sim_job sim_job_t;


typedef enum {
  SIM_EVENT_PERIODIC_TASK_ARRIVAL,
  SIM_EVENT_SPORADIC_JOB_ARRIVAL,
  SIM_EVENT_APERIODIC_JOB_ARRIVAL,
  SIM_EVENT_JOB_DONE,
  SIM_EVENT_TIMER,
  SIM_EVENT_PRINT_ALL,
  SIM_EVENT_PRINT_STATS,
  SIM_EVENT_PRINT_JOB_QUEUES,
  SIM_EVENT_PRINT_EVENT_QUEUE,
  SIM_EVENT_DISPLAY_QUEUE_DEPTHS,
} sim_event_type_t;

// Who owns an event (who is responsible for eventually freeing it):
//
//   SIM_EVENT_NEW       - just created (or unlinked with sim_event_queue_delete()).
//                         Owned by whoever holds the pointer, normally the scheduler.
//                         It must be posted, or destroyed with sim_event_destroy().
//   SIM_EVENT_PENDING   - sitting in the event queue, waiting for its time.
//                         Owned by the event queue. A scheduler that no longer wants
//                         the event calls sim_event_queue_cancel(), after which the
//                         pointer is invalid.
//   SIM_EVENT_EXECUTING - removed from the queue by the simulator's main loop and
//                         currently being handled. Owned by the dispatcher, which
//                         frees it after the handler returns. A scheduler must never
//                         cancel, free, or re-post the event whose handler it is in.
typedef enum {
  SIM_EVENT_NEW,
  SIM_EVENT_PENDING,
  SIM_EVENT_EXECUTING,
} sim_event_state_t;

// nothing in this struct may be modified by schedulers
typedef struct sim_event {
  // details about the event
  uint64_t id;
  double timestamp;
  sim_event_type_t type;
  sim_event_state_t state;

  // the simulation context
  sim_context_t* context;

  // the job this event is associated with
  // set to NULL if there is no associated job
  sim_job_t* job;

  // an event can be in only one list at a time
  struct list_head node;
} sim_event_t;


// must be called to create an event (state SIM_EVENT_NEW)
sim_event_t* sim_event_create(double           time,
                              sim_context_t*   context,
                              sim_event_type_t type,
                              sim_job_t*       job);

// free an event that is NOT in the event queue
// (schedulers normally use sim_event_queue_cancel() instead, which
//  removes a pending event from the queue and then destroys it)
void sim_event_destroy(sim_event_t* event);

// called internally by the main simulation loop
void sim_event_dispatch(sim_event_t* event);

// called internally to print event details
void sim_event_print(sim_event_t* event, FILE* f);

// called internally when events are completed
void sim_event_complete(sim_event_t* event);

// true if the event is any kind of job/task arrival
bool sim_event_is_arrival(sim_event_t* event);
