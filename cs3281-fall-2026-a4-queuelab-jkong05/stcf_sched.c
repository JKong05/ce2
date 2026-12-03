// Queueing/Scheduling Lab: shortest time-to-completion first scheduler
//
// Preemptive version of SJF. The job queue is kept ordered by remaining size
// (smallest first, ties by lower job ID) and always includes the running job. 
// When a job arrives, the running job is charged for the time it has executed;
// if the head of the queue is a different job with strictly less remaining
// work, the running job is preempted.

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
#define DEBUG_STCF_SCHED 0

#if DEBUG_STCF_SCHED
#define DEBUG(fmt, args...) DEBUG_PRINT("stcf_sched: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("stcf_sched: " fmt, ##args)
#define INFO(fmt, args...)  INFO_PRINT("stcf_sched: " fmt, ##args)


// Struct definition that holds state for this scheduler
//
// context->aperiodic_queue holds every unfinished job, INCLUDING the one
// that is running. curr_job says which one that is.
typedef struct sched_state {
  sim_sched_t* sim;
  sim_job_t*   curr_job;     // the job on the CPU, or NULL when the CPU is idle
  sim_event_t* done_event;   // pending JOB_DONE of curr_job (NULL if none)
  double       start_time;   // when curr_job was last put on the CPU or charged
} sched_state_t;


// Initialization for the scheduler
static int initialize(void* state, sim_context_t* context) {
  sched_state_t* s = (sched_state_t*)state;

  // nothing is scheduled initially
  s->curr_job   = NULL;
  s->done_event = NULL;
  s->start_time = 0.0;

  return 0;
}


// Order jobs by remaining size, smallest first; ties go to the lower job ID.
// Compare the doubles rather than subtracting them.
static int job_compare(sim_job_t* lhs, sim_job_t* rhs) {
  if (lhs->remaining_size < rhs->remaining_size) return -1;
  if (lhs->remaining_size > rhs->remaining_size) return 1;
  if (lhs->id < rhs->id) return -1;
  if (lhs->id > rhs->id) return 1;
  return 0;
}


// Put a job on the CPU: post its JOB_DONE event, remember it so it can be
// cancelled on preemption, and tell the simulator the job is running.
static int run_job(sched_state_t* s,
                   sim_context_t* context,
                   double         current_time,
                   sim_job_t*     job) {

  DEBUG("Time[%lf] running job %lu for %lf\n", current_time, job->id, job->remaining_size);

  sim_event_t* event = sim_event_create(current_time + job->remaining_size,
                                        context,
                                        SIM_EVENT_JOB_DONE,
                                        job);
  if (!event) {
    ERROR("failed to allocate event\n");
    return -1;
  }

  // the event queue now owns the event; we keep a pointer only so that we
  // can cancel it if this job is preempted
  sim_event_queue_post(&context->event_queue, event);
  s->done_event = event;
  s->curr_job   = job;
  s->start_time = current_time;

  // instrumentation only: lets the simulator measure response time
  sim_context_inform_job_run(context, job);

  return 0;
}


// Charge the running job for the time it has executed since start_time, move
// it to its new position in the queue, and restart its accounting interval.
static void charge_running_job(sched_state_t* s,
                               sim_context_t* context,
                               double         current_time) {
  sim_job_t* job = s->curr_job;
  if (!job) {
    return;
  }

  double elapsed = current_time - s->start_time;
  sim_job_set_remaining_size(job, job->remaining_size - elapsed);
  s->start_time = current_time;

  // its position in the ordered queue may have changed
  sim_job_queue_remove(&context->aperiodic_queue, job);
  sim_job_queue_enqueue_in_order(&context->aperiodic_queue, job, job_compare);

  DEBUG("Time[%lf] charged job %lu, %lf remaining\n", current_time, job->id, job->remaining_size);
}


// Function called when an aperiodic job arrives
static sim_sched_acceptance_t aperiodic_job_arrival(void*          state,
                                                    sim_context_t* context,
                                                    double         current_time,
                                                    sim_job_t*     job) {

  sched_state_t* s = (sched_state_t*)state;

  DEBUG("Time[%lf] ARRIVAL, job %lu size %lf\n", current_time, job->id, job->initial_size);

  // insert the new job in order of remaining size (ties by job ID)
  sim_job_queue_enqueue_in_order(&context->aperiodic_queue, job, job_compare);

  // account for the execution the running job has done so far
  charge_running_job(s, context, current_time);

  // Several jobs can arrive at the same instant. Wait until all of them
  // are in the queue before deciding what to run.
  if (sim_context_arrivals_pending_now(context)) {
    DEBUG("more arrivals at time %lf, deferring the decision\n", current_time);
    return SIM_SCHED_ACCEPT;
  }

  sim_job_t* head = sim_job_queue_peek(&context->aperiodic_queue);

  if (!s->curr_job) {
    // CPU is idle: run the head of the queue
    DEBUG("CPU is idle, starting job %lu\n", head->id);
    if (run_job(s, context, current_time, head)) {
      return SIM_SCHED_REJECT;
    }
  } else if (head != s->curr_job &&
             head->remaining_size < s->curr_job->remaining_size) {
    // preempt only for STRICTLY less remaining work
    DEBUG("preempting job %lu for job %lu\n", s->curr_job->id, head->id);

    // the old job's JOB_DONE is no longer valid: cancel it (this frees it)
    sim_event_queue_cancel(&context->event_queue, s->done_event);
    s->done_event = NULL;

    if (run_job(s, context, current_time, head)) {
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

  // The JOB_DONE event we are handling is executing and belongs to the
  // dispatcher: do not cancel it, just forget our pointer.
  s->done_event = NULL;
  s->curr_job   = NULL;

  // remove the job from the job queue
  sim_job_queue_remove(&context->aperiodic_queue, job);

  // mark the job as completed (this frees it; do not use `job` afterwards)
  if (sim_job_complete(context, job)) {
    ERROR("failed to complete job\n");
    return;
  }

  // the head is the job with the least remaining work (possibly one that was
  // preempted earlier)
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
  // nothing to do in this scheduler: it never posts TIMER events
  DEBUG("ignoring timer interrupt\n");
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
__attribute__((constructor)) void stcf_sched_init() {
  sched_state_t* my_state = malloc(sizeof(sched_state_t));
  if (!my_state) {
    ERROR("failed to allocate scheduler state\n");
    return;
  }
  memset(my_state, 0, sizeof(sched_state_t));

  // IMPORTANT: the string here is the name of this scheduler and MUST match the expected name
  my_state->sim = sim_sched_register("stcf_sched", my_state, &ops);
}
