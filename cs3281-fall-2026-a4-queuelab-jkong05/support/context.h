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

#include "eventqueue.h"
#include "jobqueue.h"
#include "scheduler.h"


// forward declarations to avoid header dependency
typedef struct sim_sched sim_sched_t;

// nothing in this struct may be modified directly by schedulers
// (schedulers change it only through the functions declared below)
typedef struct sim_context {
  // the queues of events and jobs
  sim_event_queue_t event_queue;
  sim_job_queue_t realtime_queue;
  // The scheduler's queue of unfinished aperiodic jobs. By convention the
  // job that is currently running stays in this queue too; the scheduler's
  // own state records which job that is. The head of the queue is therefore
  // not necessarily the running job.
  sim_job_queue_t aperiodic_queue;

  // scheduler to use and quantum for it
  sim_sched_t* scheduler;
  double quantum;

  // output log files
  FILE* queuelen_file;
  FILE* log_file;
  FILE* job_file;

  // the job the scheduler most recently put on the CPU via
  // sim_context_inform_job_run(), or NULL if none / it has completed
  sim_job_t* running_job;
  // bookkeeping for zero-duration selections (see sim_context_inform_job_run)
  sim_job_t* displaced_job;
  double     displaced_at;

  // the remainder is statistics tracking
  uint64_t num_periodic_tasks;
  uint64_t num_periodic_tasksrejected;
  uint64_t num_periodic_jobs;
  uint64_t num_periodic_misses;
  double sum_periodic_misssize;
  double sum_periodic_missratio;
  double sum2_periodic_misssize;
  double sum2_periodic_missratio;

  uint64_t num_sporadic_jobs;
  uint64_t num_sporadic_jobsrejected;
  uint64_t num_sporadic_misses;
  double sum_sporadic_misssize;
  double sum_sporadic_missratio;
  double sum2_sporadic_misssize;
  double sum2_sporadic_missratio;

  // aperiodic job statistics
  //   turnaround = completion time - arrival time
  //   response   = first CPU service time - arrival time
  //   waiting    = turnaround - CPU demand (this is a CPU-only model)
  //   slowdown   = turnaround / CPU demand
  uint64_t num_aperiodic_arrived;
  uint64_t num_aperiodic_completed;
  uint64_t num_aperiodic_unrecorded_service; // completed jobs whose first service
                                             // was never reported with
                                             // sim_context_inform_job_run()
  double sum_turnaround;
  double sum2_turnaround;
  double sum_response;
  double sum2_response;
  double sum_waiting;
  double sum2_waiting;
  double sum_slowdown;
  double sum2_slowdown;
  double last_completion_time;               // -1 until a job completes

  uint64_t num_timer_interrupts;
  uint64_t num_dispatches;                   // inform_job_run calls that put a
                                             // different job on the CPU
} sim_context_t;


/* Functions used by the simulator itself */

// initialize a simulation context with a given scheduler and quantum
int sim_context_init(sim_context_t* context, char* sched_name, double quantum);

// deinitialize a simulation context
void sim_context_deinit(sim_context_t* context);

// load events from a workload file
int sim_context_load_events(sim_context_t* context, char* filename);

// begin the simulation
int sim_context_begin(sim_context_t* context);

// dispatch an event, and free it afterwards
void sim_context_dispatch_event(sim_context_t* c, sim_event_t* e);

// get the next event
sim_event_t* sim_context_get_next_event(sim_context_t* context);


/* Functions schedulers may call */

// current simulation time (the timestamp of the event being handled)
double sim_context_get_current_time(sim_context_t* c);

// True if another job arrival with the current timestamp is still waiting
// in the event queue. Several jobs can arrive at the same instant; a
// scheduler that wants to see all of them before choosing what to run
// should enqueue the arriving job and return when this is true. The last
// arrival at that instant sees false and makes the decision.
bool sim_context_arrivals_pending_now(sim_context_t* c);

// Tell the simulator that `job` is now running on the CPU. Call this every
// time the scheduler starts or resumes a job (it is harmless to call it for
// the job that is already running). The simulator uses it to measure
// response time (arrival to first CPU service). It has no effect on the
// schedule itself.
void sim_context_inform_job_run(sim_context_t* c, sim_job_t* job);


/* Functions for printing */

void sim_context_print_stats(sim_context_t* c, FILE* f);
void sim_context_print_job_queues(sim_context_t* c, FILE* f);
void sim_context_print_event_queue(sim_context_t* c, FILE* f);
void sim_context_print_all(sim_context_t* c, FILE* f);
void sim_context_display_queue_depths(sim_context_t* c);

// one machine-readable line with the final results of the whole run
void sim_context_print_result_line(sim_context_t* c, FILE* f, const char* workload);


/* Functions called internally when events are dispatched */

void sim_context_inform_job_done(sim_context_t* c, sim_job_t* job);
void sim_context_inform_job_arrival(sim_context_t* c, sim_job_t* job);
void sim_context_inform_task_arrival(sim_context_t* c, sim_job_t* job);
void sim_context_inform_task_acceptance(sim_context_t* c, sim_job_t* job, sim_sched_acceptance_t rc);
void sim_context_inform_job_acceptance(sim_context_t* c, sim_job_t* job, sim_sched_acceptance_t rc);
void sim_context_inform_timer_interrupt(sim_context_t* c);
