// Queueing/Scheduling Lab: first-in, first-out (FIFO) scheduler
//
// This is the supplied example. Your schedulers will have the same shape:
// a state struct, a few handler functions, an ops table, and a constructor
// that registers the scheduler under its name.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "context.h"
#include "event.h"
#include "job.h"
#include "jobqueue.h"
#include "scheduler.h"

// Enable debugging for this scheduler? 1=True
// Be sure to rename this for each scheduler
#define DEBUG_FIFO_SCHED 1

#if DEBUG_FIFO_SCHED
#define DEBUG(fmt, args...) DEBUG_PRINT("fifo_sched: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("fifo_sched: " fmt, ##args)
#define INFO(fmt, args...)  INFO_PRINT("fifo_sched: " fmt, ##args)


// Struct definition that holds state for this scheduler
//
// Note the convention used throughout this lab: context->aperiodic_queue
// holds every unfinished job, INCLUDING the one that is running. The
// scheduler's own state says which job that is. Nothing in the queue
// itself marks a job as running, and the head of the queue is not
// necessarily the running job.
typedef struct sched_state {
  sim_sched_t* sim;
  sim_job_t*   curr_job;   // the job on the CPU, or NULL when the CPU is idle
} sched_state_t;


// Initialization for the scheduler
static int initialize(void* state, sim_context_t* context) {
  sched_state_t* s = (sched_state_t*)state;

  // nothing is scheduled initially
  s->curr_job = NULL;

  return 0;
}


// Put a job on the CPU and run it to completion:
// post the JOB_DONE event for it and tell the simulator it is running.
static int run_job(sched_state_t* s,
                   sim_context_t* context,
                   double         current_time,
                   sim_job_t*     job) {

  DEBUG("Time[%lf] running job %lu for %lf\n", current_time, job->id, job->remaining_size);

  // create an event for when this job is done
  sim_event_t* event = sim_event_create(current_time + job->remaining_size,
                                        context,
                                        SIM_EVENT_JOB_DONE,
                                        job);
  if (!event) {
    ERROR("failed to allocate event\n");
    return -1;
  }

  // post the event to the queue; the event queue now owns it
  sim_event_queue_post(&context->event_queue, event);
  s->curr_job = job;

  // instrumentation only: lets the simulator measure response time
  sim_context_inform_job_run(context, job);

  return 0;
}


// Function called when an aperiodic job arrives
static sim_sched_acceptance_t aperiodic_job_arrival(void*          state,
                                                    sim_context_t* context,
                                                    double         current_time,
                                                    sim_job_t*     job) {

  sched_state_t* s = (sched_state_t*)state;

  DEBUG("Time[%lf] ARRIVAL, job %lu size %lf\n", current_time, job->id, job->initial_size);

  // add the job to the end of the queue of jobs
  sim_job_queue_enqueue(&context->aperiodic_queue, job);

  // Several jobs can arrive at the same instant. Wait until all of them
  // are in the queue before deciding what to run; the last arrival at this
  // instant will see no more pending arrivals and make the decision.
  if (sim_context_arrivals_pending_now(context)) {
    DEBUG("more arrivals at time %lf, deferring the decision\n", current_time);
    return SIM_SCHED_ACCEPT;
  }

  // only start a new job if there is not one already running
  if (!s->curr_job) {
    // choose from the queue, not necessarily the job that just arrived
    sim_job_t* next = sim_job_queue_peek(&context->aperiodic_queue);
    DEBUG("CPU is idle, starting job %lu\n", next->id);
    if (run_job(s, context, current_time, next)) {
      return SIM_SCHED_REJECT;
    }
  }

  return SIM_SCHED_ACCEPT;
}


// Function called when a job is finished
static void job_done(void*          state,
                     sim_context_t* context,
                     double         current_time,
                     sim_job_t*     job) {

  sched_state_t* s = (sched_state_t*)state;

  DEBUG("TIME[%lf] DONE, job %lu\n", current_time, job->id);

  // remove the job from the job queue; the CPU is now idle
  sim_job_queue_remove(&context->aperiodic_queue, job);
  s->curr_job = NULL;

  // mark the job as completed (this frees it; do not use `job` afterwards)
  if (sim_job_complete(context, job)) {
    ERROR("failed to complete job\n");
    return;
  }

  // check if there is a next job at the front of the queue
  sim_job_t* next = sim_job_queue_peek(&context->aperiodic_queue);

  // if there is no job, we're done here
  if (!next) {
    DEBUG("no more jobs in queue\n");
    return;
  }

  // there is a job, so we will run it
  DEBUG("%lf switching to job %lu\n", current_time, next->id);
  run_job(s, context, current_time, next);
}


// Function called when a timeslice expires
static void timer_interrupt(void*          state,
                            sim_context_t* context,
                            double         current_time) {
  // nothing to do in this scheduler: it never posts TIMER events
  DEBUG("ignoring timer interrupt\n");
}


/* Scheduler configuration */

// Map of the generic scheduler operations into specific function calls in this scheduler
// Each of these lines should be a function pointer to a function within this file
static sim_sched_ops_t ops = {
  .init = initialize,

  // Only aperiodic jobs will occur in this lab
  .periodic_job_arrival  = NULL,
  .sporadic_job_arrival  = NULL,
  .aperiodic_job_arrival = aperiodic_job_arrival,

  // job status calls
  .job_done        = job_done,
  .timer_interrupt = timer_interrupt,
};

// Register this scheduler with the simulation
// All functions with the `constructor` attribute run _before_ `main()` is called
// Note that the name of this function MUST be unique
__attribute__((constructor)) void fifo_sched_init() {
  sched_state_t* my_state = malloc(sizeof(sched_state_t));
  if (!my_state) {
    ERROR("failed to allocate scheduler state\n");
    return;
  }
  memset(my_state, 0, sizeof(sched_state_t));

  // IMPORTANT: the string here is the name of this scheduler and MUST match the expected name
  my_state->sim = sim_sched_register("fifo_sched", my_state, &ops);
}
