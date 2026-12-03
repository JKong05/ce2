// Queueing/Scheduling Lab: round robin scheduler
// 
// Jobs wait in arrival order. The job at the head of the queue runs for at
// most one quantum (context->quantum). If it still has work left when the
// quantum expires, it goes to the back of the queue and the new head runs with
// a fresh quantum. Arrivals never preempt.
//
// One event per dispatch: when a job is put on the CPU we post exactly one
// event, a TIMER one quantum from now if more than a quantum of work remains,
// otherwise its JOB_DONE. The posted event is always the next thing that
// happens to the running job, so nothing ever needs to be cancelled.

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
#define DEBUG_RR_SCHED 0

#if DEBUG_RR_SCHED
#define DEBUG(fmt, args...) DEBUG_PRINT("rr_sched: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("rr_sched: " fmt, ##args)
#define INFO(fmt, args...)  INFO_PRINT("rr_sched: " fmt, ##args)

// Remaining sizes are reduced by one quantum at a time, so after many turns a
// job that needs exactly k quanta can be left with a tiny rounding error
// (e.g. 0.01000000000000002 instead of 0.01). Treat a job within this
// tolerance of one quantum as finishing at the boundary.
#define EPSILON 1e-9


// Struct definition that holds state for this scheduler
//
// context->aperiodic_queue holds every unfinished job, INCLUDING the one
// that is running. curr_job says which one that is.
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


// Put a job on the CPU for at most one quantum: post either its TIMER (more
// than a quantum of work left) or its JOB_DONE (it finishes within the
// quantum), and tell the simulator it is running.
static int run_job(sched_state_t* s,
                   sim_context_t* context,
                   double         current_time,
                   sim_job_t*     job) {

  sim_event_t* event;

  if (job->remaining_size > context->quantum + EPSILON) {
    DEBUG("Time[%lf] running job %lu for one quantum (%lf), %lf remaining\n",
          current_time, job->id, context->quantum, job->remaining_size);
    event = sim_event_create(current_time + context->quantum,
                             context,
                             SIM_EVENT_TIMER,
                             job);
  } else {
    DEBUG("Time[%lf] running job %lu to completion (%lf)\n",
          current_time, job->id, job->remaining_size);
    event = sim_event_create(current_time + job->remaining_size,
                             context,
                             SIM_EVENT_JOB_DONE,
                             job);
  }

  if (!event) {
    ERROR("failed to allocate event\n");
    return -1;
  }

  // the event queue now owns the event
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

  // arrivals go to the back of the queue and never preempt
  sim_job_queue_enqueue(&context->aperiodic_queue, job);

  // Several jobs can arrive at the same instant. Wait until all of them
  // are in the queue before deciding what to run.
  if (sim_context_arrivals_pending_now(context)) {
    DEBUG("more arrivals at time %lf, deferring the decision\n", current_time);
    return SIM_SCHED_ACCEPT;
  }

  // only start a job if the CPU is idle
  if (!s->curr_job) {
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

  // the next job is at the head of the queue; it gets a fresh quantum
  sim_job_t* next = sim_job_queue_peek(&context->aperiodic_queue);

  if (!next) {
    DEBUG("no more jobs in queue\n");
    return;
  }

  DEBUG("%lf switching to job %lu\n", current_time, next->id);
  run_job(s, context, current_time, next);
}


// Function called when a timeslice expires
static void timer_interrupt(void*          state,
                            sim_context_t* context,
                            double         current_time) {

  sched_state_t* s = (sched_state_t*)state;
  sim_job_t* job = s->curr_job;

  if (!job) {
    // should not happen: we post one event per dispatch
    ERROR("timer interrupt with no running job\n");
    return;
  }

  DEBUG("TIME[%lf] TIMER, job %lu expired\n", current_time, job->id);

  // The job ran for exactly one quantum. Charge exactly that, not
  // "now - start", to avoid floating-point error in the remaining size.
  sim_job_set_remaining_size(job, job->remaining_size - context->quantum);

  // move it behind everything that is already waiting (including arrivals
  // at this same instant, which the event ordering already admitted)
  sim_job_queue_remove(&context->aperiodic_queue, job);
  sim_job_queue_enqueue(&context->aperiodic_queue, job);

  // run the new head with a fresh quantum; it may be the same job if it is
  // the only one in the queue
  sim_job_t* next = sim_job_queue_peek(&context->aperiodic_queue);
  DEBUG("%lf switching to job %lu\n", current_time, next->id);
  run_job(s, context, current_time, next);
}


/* Scheduler configuration */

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
// Note that the name of this function MUST be unique
__attribute__((constructor)) void rr_sched_init() {
  sched_state_t* my_state = malloc(sizeof(sched_state_t));
  if (!my_state) {
    ERROR("failed to allocate scheduler state\n");
    return;
  }
  memset(my_state, 0, sizeof(sched_state_t));

  // IMPORTANT: the string here is the name of this scheduler and MUST match the expected name
  my_state->sim = sim_sched_register("rr_sched", my_state, &ops);
}