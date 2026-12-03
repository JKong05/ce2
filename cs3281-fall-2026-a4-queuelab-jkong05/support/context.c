/*
 *  Queueing/Scheduling Lab
 *
 *  Copyright (c) 2022 Peter Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi
 *
 *  Original Queuesim tool is Copyright (c) 2005 Peter Dinda
 */

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "context.h"
#include "debug.h"
#include "event.h"
#include "eventqueue.h"
#include "scheduler.h"


// control debugging prints throughout this file
#if DEBUG_CONTEXT
#define DEBUG(fmt, args...) DEBUG_PRINT("context: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("context: " fmt, ##args)
#define INFO(fmt, args...)  INFO_PRINT("context: " fmt, ##args)


/* Internal helper functions */

// logs status of all queues
static void sim_context_write_queue_info(sim_context_t* c) {
  fprintf(c->queuelen_file, "%lf %lu %lf %lf %lu %lf %lf\n",
          sim_context_get_current_time(c),
          c->realtime_queue.num_jobs,
          sim_job_queue_get_total_time(&c->realtime_queue),
          sim_job_queue_get_total_remaining_time(&c->realtime_queue),
          c->aperiodic_queue.num_jobs,
          sim_job_queue_get_total_time(&c->aperiodic_queue),
          sim_job_queue_get_total_remaining_time(&c->aperiodic_queue));
  fflush(c->queuelen_file);
}

// sample standard deviation from a sum and a sum of squares
static double sim_context_stddev(uint64_t n, double sum, double sum2) {
  if (n < 2) {
    return 0.0;
  }
  double var = (sum2 - (sum * sum / n)) / (n - 1);
  return var > 0 ? sqrt(var) : 0.0;
}

// create a directory and any missing parents (like mkdir -p)
static int sim_context_mkdir_p(const char* path) {
  char buf[1024];
  size_t len = strlen(path);
  if (len == 0 || len >= sizeof(buf)) {
    errno = ENAMETOOLONG;
    return -1;
  }
  memcpy(buf, path, len + 1);
  for (char* p = buf + 1; *p; p++) {
    if (*p == '/') {
      *p = 0;
      if (mkdir(buf, 0755) && errno != EEXIST) {
        return -1;
      }
      *p = '/';
    }
  }
  if (mkdir(buf, 0755) && errno != EEXIST) {
    return -1;
  }
  return 0;
}

// open one log file inside the log directory
static FILE* sim_context_open_log(const char* logdir, const char* name) {
  char path[1024];
  snprintf(path, sizeof(path), "%s/%s", logdir, name);
  FILE* f = fopen(path, "w");
  if (!f) {
    ERROR("failed to open log file %s: %s\n", path, strerror(errno));
  }
  return f;
}


/* Public functions */

int sim_context_init(sim_context_t* context, char* sched_name, double quantum) {

  // intialize simulation state
  memset(context, 0, sizeof(*context));
  context->quantum              = quantum;
  context->running_job          = NULL;
  context->last_completion_time = -1.0;

  // connect to the user-selected scheduler
  if (!(context->scheduler = sim_sched_find(sched_name))) {
    ERROR("cannot find scheduler named %s\n", sched_name);
    return -1;
  }

  // open log files (the directory can be redirected with QUEUESIM_LOGDIR,
  // which lets several runs proceed at once without clobbering each other)
  const char* logdir = getenv("QUEUESIM_LOGDIR");
  if (!logdir || !*logdir) {
    logdir = "logs";
  }
  if (sim_context_mkdir_p(logdir)) {
    ERROR("cannot create log directory %s: %s\n", logdir, strerror(errno));
    return -1;
  }
  if (!(context->queuelen_file = sim_context_open_log(logdir, "queuesim.queuelen.out"))) {
    return -1;
  }
  if (!(context->log_file = sim_context_open_log(logdir, "queuesim.log.out"))) {
    return -1;
  }
  if (!(context->job_file = sim_context_open_log(logdir, "queuesim.job.out"))) {
    return -1;
  }

  // initialize the queues
  sim_event_queue_init(&context->event_queue);
  sim_job_queue_init(&context->realtime_queue);
  sim_job_queue_init(&context->aperiodic_queue);

  return 0;
}

void sim_context_deinit(sim_context_t* c) {
  fclose(c->queuelen_file);
  fclose(c->log_file);
  fclose(c->job_file);
}

int sim_context_load_events(sim_context_t* context, char* filename) {

  FILE* in = fopen(filename, "r");
  if (!in) {
    ERROR("Can't read events from %s\n", filename);
    return -1;
  }

  // read in events from file
  char b[1024];
  char cmd[1024];
  while (!feof(in)) {
    char* buf = b;
    sim_event_t* event = NULL;
    sim_job_t* job     = NULL;

    // read in line from file
    if (!fgets(buf, 1024, in)) {
      break;
    }
    if (strlen(buf) == 0) {
      continue;
    }
    // a line longer than the buffer (for example a long comment) is read in
    // pieces; discard the rest of it so it is not parsed as more lines
    if (!strchr(buf, '\n')) {
      int ch;
      while ((ch = getc(in)) != EOF && ch != '\n') {
      }
    }

    // skip over spaces
    while (isspace(*buf)) {
      buf++;
    }
    if (*buf == 0) {
      continue;
    }

    // skip over comments
    if (toupper(buf[0]) == '#') {
      continue;
    }

    // read in command from the line
    // for each type of command:
    //  * read further arguments
    //  * create job if needed
    //  * create an event and add it to queue
    double timestamp = 0;
    cmd[0] = 0;
    if (sscanf(buf, "%lf %1023s", &timestamp, cmd) != 2) {
      ERROR("cannot parse workload line: %s", buf);
      fclose(in);
      return -1;
    }

    if (!strcasecmp(cmd, "APERIODIC_JOB_ARRIVAL")) {
      double size        = 0;
      long long priority = 0;
      if (sscanf(buf, "%lf %s %lf %lld", &timestamp, cmd, &size, &priority) < 3) {
        ERROR("APERIODIC_JOB_ARRIVAL needs a size: %s", buf);
        fclose(in);
        return -1;
      }
      if (!isfinite(timestamp) || timestamp < 0 || !isfinite(size) || size < 0 || priority < 0) {
        ERROR("APERIODIC_JOB_ARRIVAL needs a finite non-negative time and size and a non-negative priority: %s", buf);
        fclose(in);
        return -1;
      }

      if (!(job = sim_job_create(SIM_JOB_APERIODIC,
                                 timestamp,
                                 size,
                                 size,
                                 (uint64_t)priority,
                                 0,
                                 0,
                                 1,
                                 0))) {
        ERROR("failed to allocate job\n");
        fclose(in);
        return -1;
      }

      if (!(event = sim_event_create(timestamp,
                                     context,
                                     SIM_EVENT_APERIODIC_JOB_ARRIVAL,
                                     job))) {
        ERROR("failed to allocate event\n");
        fclose(in);
        return -1;
      }

      sim_event_queue_post(&context->event_queue, event);

      continue;
    }

    if (!strcasecmp(cmd, "SPORADIC_JOB_ARRIVAL")) {
      double size     = 0;
      double deadline = 0;
      sscanf(buf, "%lf %s %lf %lf", &timestamp, cmd, &size, &deadline);

      if (!(job = sim_job_create(SIM_JOB_SPORADIC,
                                 timestamp,
                                 size,
                                 size,
                                 0,
                                 0,
                                 0,
                                 1,
                                 deadline))) {
        ERROR("failed to allocate job\n");
        fclose(in);
        return -1;
      }

      if (!(event = sim_event_create(timestamp,
                                     context,
                                     SIM_EVENT_SPORADIC_JOB_ARRIVAL,
                                     job))) {
        ERROR("failed to allocate event\n");
        fclose(in);
        return -1;
      }

      sim_event_queue_post(&context->event_queue, event);

      continue;
    }

    if (!strcasecmp(cmd, "PERIODIC_TASK_ARRIVAL")) {
      double deadline = 0;
      double size     = 0;
      int numiters    = 0;
      sscanf(buf, "%lf %s %lf %lf %d", &timestamp, cmd, &deadline, &size, &numiters);

      if (!(job = sim_job_create(SIM_JOB_PERIODIC,
                                 timestamp,
                                 size,
                                 size,
                                 0,
                                 0,
                                 deadline,
                                 numiters,
                                 timestamp + deadline))) {
        ERROR("failed to allocate job\n");
        fclose(in);
        return -1;
      }

      if (!(event = sim_event_create(timestamp,
                                     context,
                                     SIM_EVENT_PERIODIC_TASK_ARRIVAL,
                                     job))) {
        ERROR("failed to allocate event\n");
        fclose(in);
        return -1;
      }

      sim_event_queue_post(&context->event_queue, event);

      continue;
    }

    // the remaining commands are diagnostic events with no job
    sim_event_type_t diag_type;
    if (!strcasecmp(cmd, "PRINT_ALL")) {
      diag_type = SIM_EVENT_PRINT_ALL;
    } else if (!strcasecmp(cmd, "PRINT_STATS")) {
      diag_type = SIM_EVENT_PRINT_STATS;
    } else if (!strcasecmp(cmd, "PRINT_JOB_QUEUES")) {
      diag_type = SIM_EVENT_PRINT_JOB_QUEUES;
    } else if (!strcasecmp(cmd, "PRINT_EVENT_QUEUE")) {
      diag_type = SIM_EVENT_PRINT_EVENT_QUEUE;
    } else if (!strcasecmp(cmd, "DISPLAY_QUEUE_DEPTHS")) {
      diag_type = SIM_EVENT_DISPLAY_QUEUE_DEPTHS;
    } else {
      ERROR("unknown workload command %s\n", cmd);
      fclose(in);
      return -1;
    }

    if (!(event = sim_event_create(timestamp, context, diag_type, NULL))) {
      ERROR("failed to allocate event\n");
      fclose(in);
      return -1;
    }

    sim_event_queue_post(&context->event_queue, event);
  }

  // close workload file
  fclose(in);
  return 0;
}

int sim_context_begin(sim_context_t* context) {
  return sim_sched_init(context->scheduler, context);
}

void sim_context_print_stats(sim_context_t* c, FILE* f) {
  fprintf(f, "--------------------------------------------------------------------------------\n");
  fprintf(f, "Statistics for time %lf\n\n", sim_context_get_current_time(c));

  fprintf(f, "number of periodic tasks:               %lu\n", c->num_periodic_tasks);
  fprintf(f, "number of sporadic jobs:                %lu\n", c->num_sporadic_jobs);
  fprintf(f, "number of aperiodic jobs arrived:       %lu\n", c->num_aperiodic_arrived);
  fprintf(f, "number of aperiodic jobs completed:     %lu\n", c->num_aperiodic_completed);
  if (c->last_completion_time >= 0) {
    fprintf(f, "last job completion time:               %lf\n", c->last_completion_time);
  } else {
    fprintf(f, "last job completion time:               none\n");
  }
  fprintf(f, "\n");

  fprintf(f, "number of timer interrupts:             %lu\n", c->num_timer_interrupts);
  fprintf(f, "number of job dispatches:               %lu\n\n", c->num_dispatches);

  if (c->num_periodic_tasks != 0) {
    fprintf(f, "number of rejected periodic tasks:      %lu\n", c->num_periodic_tasksrejected);
    fprintf(f, "number of periodic jobs:                %lu\n", c->num_periodic_jobs);
    fprintf(f, "number of missing periodic jobs:        %lu\n", c->num_periodic_misses);
    fprintf(f, "average miss size:                      %lf\n",
            c->num_periodic_misses == 0 ? 0 : (c->sum_periodic_misssize / c->num_periodic_misses));
    fprintf(f, "stddev miss size:                       %lf\n",
            sim_context_stddev(c->num_periodic_misses, c->sum_periodic_misssize, c->sum2_periodic_misssize));
    fprintf(f, "average miss ratio:                     %lf\n",
            c->num_periodic_misses == 0 ? 0 : (c->sum_periodic_missratio / c->num_periodic_misses));
    fprintf(f, "stddev miss ratio:                      %lf\n\n",
            sim_context_stddev(c->num_periodic_misses, c->sum_periodic_missratio, c->sum2_periodic_missratio));
  }

  if (c->num_sporadic_jobs != 0) {
    fprintf(f, "number of rejected sporadic jobs:       %lu\n", c->num_sporadic_jobsrejected);
    fprintf(f, "number of missing sporadic jobs:        %lu\n", c->num_sporadic_misses);
    fprintf(f, "average miss size:                      %lf\n",
            c->num_sporadic_misses == 0 ? 0 : (c->sum_sporadic_misssize / c->num_sporadic_misses));
    fprintf(f, "stddev miss size:                       %lf\n",
            sim_context_stddev(c->num_sporadic_misses, c->sum_sporadic_misssize, c->sum2_sporadic_misssize));
    fprintf(f, "average miss ratio:                     %lf\n",
            c->num_sporadic_misses == 0 ? 0 : (c->sum_sporadic_missratio / c->num_sporadic_misses));
    fprintf(f, "stddev miss ratio:                      %lf\n\n",
            sim_context_stddev(c->num_sporadic_misses, c->sum_sporadic_missratio, c->sum2_sporadic_missratio));
  }

  if (c->num_aperiodic_completed != 0) {
    uint64_t n = c->num_aperiodic_completed;
    fprintf(f, "average turnaround time:                %lf\n", c->sum_turnaround / n);
    fprintf(f, "stddev turnaround time:                 %lf\n",
            sim_context_stddev(n, c->sum_turnaround, c->sum2_turnaround));
    fprintf(f, "average response time:                  %lf\n", c->sum_response / n);
    fprintf(f, "stddev response time:                   %lf\n",
            sim_context_stddev(n, c->sum_response, c->sum2_response));
    fprintf(f, "average waiting time:                   %lf\n", c->sum_waiting / n);
    fprintf(f, "stddev waiting time:                    %lf\n",
            sim_context_stddev(n, c->sum_waiting, c->sum2_waiting));
    fprintf(f, "average slowdown:                       %lf\n", c->sum_slowdown / n);
    fprintf(f, "stddev slowdown:                        %lf\n",
            sim_context_stddev(n, c->sum_slowdown, c->sum2_slowdown));
    if (c->num_aperiodic_unrecorded_service != 0) {
      fprintf(f, "WARNING: %lu completed jobs never had sim_context_inform_job_run() called\n"
                 "         for them, so their response time was recorded as 0\n",
              c->num_aperiodic_unrecorded_service);
    }
  }
  fprintf(f, "--------------------------------------------------------------------------------\n");
}

void sim_context_print_result_line(sim_context_t* c, FILE* f, const char* workload) {
  uint64_t n = c->num_aperiodic_completed;
  // the workload path comes last because it may contain spaces
  fprintf(f,
          "RESULT scheduler=%s quantum=%lf"
          " arrived=%lu completed=%lu unrecorded_service=%lu"
          " end_time=%lf last_completion=%lf"
          " timer_interrupts=%lu dispatches=%lu"
          " mean_turnaround=%lf mean_response=%lf mean_waiting=%lf mean_slowdown=%lf"
          " queue_len=%lu workload=%s\n",
          c->scheduler->name,
          c->quantum,
          c->num_aperiodic_arrived,
          n,
          c->num_aperiodic_unrecorded_service,
          sim_context_get_current_time(c),
          c->last_completion_time,
          c->num_timer_interrupts,
          c->num_dispatches,
          n == 0 ? 0.0 : c->sum_turnaround / n,
          n == 0 ? 0.0 : c->sum_response / n,
          n == 0 ? 0.0 : c->sum_waiting / n,
          n == 0 ? 0.0 : c->sum_slowdown / n,
          c->aperiodic_queue.num_jobs,
          workload);
}

void sim_context_print_job_queues(sim_context_t* c, FILE* f) {
  fprintf(f, "REALTIME QUEUE\n====================\n");
  sim_job_queue_print(&c->realtime_queue, f);
  fprintf(f, "APERIODIC QUEUE\n====================\n");
  sim_job_queue_print(&c->aperiodic_queue, f);
}

void sim_context_print_event_queue(sim_context_t* c, FILE* f) {
  fprintf(f, "EVENT QUEUE\n====================\n");
  sim_event_queue_print(&c->event_queue, f);
}

void sim_context_print_all(sim_context_t* c, FILE* f) {
  sim_context_print_stats(c, f);
  sim_context_print_job_queues(c, f);
  sim_context_print_event_queue(c, f);
}

void sim_context_display_queue_depths(sim_context_t* context) {
  int rc = system("./tools/plot_show.pl");
  if (rc != 0) {
    ERROR("could not run ./tools/plot_show.pl (is gnuplot installed?)\n");
  }
}

bool sim_context_arrivals_pending_now(sim_context_t* c) {
  return sim_event_queue_has_arrival_at(&c->event_queue, sim_context_get_current_time(c));
}

void sim_context_inform_job_run(sim_context_t* c, sim_job_t* job) {
  double now = sim_context_get_current_time(c);

  if (c->running_job == job) {
    // the same job keeps running (for example after a timer interrupt
    // when it is still the best choice); nothing changes
    return;
  }

  // If the job we are replacing was selected at this very instant it never
  // actually received CPU time, so it must not count as having been served
  // (and that selection was not a real dispatch either).
  bool reverted = false;
  if (c->running_job && c->running_job->first_service_time == now) {
    c->running_job->first_service_time = -1.0;
    if (c->num_dispatches > 0) {
      c->num_dispatches--;
    }
    // going straight back to the job that was displaced at this instant
    // means that job never left the CPU: not a dispatch either
    if (job == c->displaced_job && c->displaced_at == now) {
      reverted = true;
    }
  } else if (c->running_job) {
    // remember whom we displace, in case the scheduler changes its mind
    // at this same instant
    c->displaced_job = c->running_job;
    c->displaced_at  = now;
  }

  if (job->first_service_time < 0) {
    job->first_service_time = now;
  }
  c->running_job = job;
  if (!reverted) {
    c->num_dispatches++;
  }

  sim_context_write_queue_info(c);
  fprintf(c->log_file, "%lf RUN ", now);
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");
}

void sim_context_inform_job_done(sim_context_t* c, sim_job_t* job) {
  double now            = sim_context_get_current_time(c);
  double turnaroundtime = now - job->arrival_time;
  double slowdown       = job->initial_size > 0 ? turnaroundtime / job->initial_size : 0.0;
  double waiting        = turnaroundtime - job->initial_size;
  double response       = 0.0;
  bool missed = false;

  job->completion_time = now;
  if (c->running_job == job) {
    c->running_job = NULL;
  }
  if (c->displaced_job == job) {
    c->displaced_job = NULL;
  }

  if (job->type == SIM_JOB_APERIODIC) {
    if (job->first_service_time >= 0) {
      response = job->first_service_time - job->arrival_time;
    } else {
      c->num_aperiodic_unrecorded_service++;
    }
    c->num_aperiodic_completed++;
    c->last_completion_time = now;
    c->sum_turnaround  += turnaroundtime;
    c->sum2_turnaround += turnaroundtime * turnaroundtime;
    c->sum_response    += response;
    c->sum2_response   += response * response;
    c->sum_waiting     += waiting;
    c->sum2_waiting    += waiting * waiting;
    c->sum_slowdown    += slowdown;
    c->sum2_slowdown   += slowdown * slowdown;
  } else {
    if (job->deadline < now) {
      missed = true;
      double misssize       = now - job->deadline;
      double avail_interval = job->deadline - job->arrival_time;
      double missratio      = misssize / avail_interval;
      if (job->type == SIM_JOB_SPORADIC) {
        c->num_sporadic_misses++;
        c->sum_sporadic_misssize   += misssize;
        c->sum2_sporadic_misssize  += misssize * misssize;
        c->sum_sporadic_missratio  += missratio;
        c->sum2_sporadic_missratio += missratio * missratio;
      } else {
        c->num_periodic_misses++;
        c->sum_periodic_misssize   += misssize;
        c->sum2_periodic_misssize  += misssize * misssize;
        c->sum_periodic_missratio  += missratio;
        c->sum2_periodic_missratio += missratio * missratio;
      }
    }
  }

  sim_context_write_queue_info(c);

  fprintf(c->log_file, "%lf DONE ", now);
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");

  if (job->type == SIM_JOB_APERIODIC) {
    // one line per completed job:
    // completion APERIODIC id arrival size first_service turnaround response waiting slowdown # details
    fprintf(c->job_file, "%lf APERIODIC %lu %lf %lf %lf %lf %lf %lf %lf # ",
            now,
            job->id,
            job->arrival_time,
            job->initial_size,
            job->first_service_time,
            turnaroundtime,
            response,
            waiting,
            slowdown);
    sim_job_print(job, c->job_file);
    fprintf(c->job_file, "\n");
  } else if (job->type == SIM_JOB_SPORADIC) {
    fprintf(c->job_file, "%lf %s %lf %lf %lf %lf # ",
            now,
            missed ? "SPORADIC_MISS" : "SPORADIC_HIT",
            job->initial_size,
            turnaroundtime,
            slowdown,
            job->deadline);
    sim_job_print(job, c->job_file);
    fprintf(c->job_file, "\n");
  } else if (job->type == SIM_JOB_PERIODIC) {
    fprintf(c->job_file, "%lf %s %lf %lf %lf %lf # ",
            now,
            missed ? "PERIODIC_MISS" : "PERIODIC_HIT",
            job->initial_size,
            turnaroundtime,
            slowdown,
            job->deadline);
    sim_job_print(job, c->job_file);
    fprintf(c->job_file, "\n");
  }
}

void sim_context_inform_job_arrival(sim_context_t* c, sim_job_t* job) {
  if (job->type == SIM_JOB_APERIODIC) {
    c->num_aperiodic_arrived++;
  } else if (job->type == SIM_JOB_PERIODIC) {
    // this should not occur
    c->num_periodic_jobs++;
  } else {
    c->num_sporadic_jobs++;
  }
  sim_context_write_queue_info(c);
  fprintf(c->log_file, "%lf JOB_ARRIVAL ", sim_context_get_current_time(c));
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");
}

void sim_context_inform_task_arrival(sim_context_t* c, sim_job_t* job) {
  if (job->first_arrival) {
    c->num_periodic_tasks++;
  }
  c->num_periodic_jobs++;
  sim_context_write_queue_info(c);
  fprintf(c->log_file, "%lf TASK_ARRIVAL ", sim_context_get_current_time(c));
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");
}

void sim_context_inform_task_acceptance(sim_context_t* c, sim_job_t* job, sim_sched_acceptance_t rc) {
  if (!job->first_arrival) {
    return;
  }

  // This must be periodic
  if (rc == SIM_SCHED_REJECT) {
    c->num_periodic_tasksrejected++;
  }

  sim_context_write_queue_info(c);

  fprintf(c->log_file, "%lf %s ", sim_context_get_current_time(c),
          (rc == SIM_SCHED_REJECT ? " PERIODIC_TASK_REJECTED " : " PERIODIC_TASK_ACCEPTED "));
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");

  fprintf(c->job_file, "%lf %s ", sim_context_get_current_time(c),
          (rc == SIM_SCHED_REJECT ? " PERIODIC_TASK_REJECTED " : " PERIODIC_TASK_ACCEPTED "));
  sim_job_print(job, c->job_file);
  fprintf(c->job_file, "\n");
}

void sim_context_inform_job_acceptance(sim_context_t* c, sim_job_t* job, sim_sched_acceptance_t rc) {
  char* acc = NULL;
  if (rc == SIM_SCHED_REJECT) {
    acc = "REJECTED";
    if (job->type != SIM_JOB_APERIODIC) {
      c->num_sporadic_jobsrejected++;
    }
  } else {
    acc = "ACCEPTED";
  }

  char* jt = NULL;
  if (job->type == SIM_JOB_APERIODIC) {
    jt = "APERIODIC";
  } else if (job->type == SIM_JOB_SPORADIC) {
    jt = "SPORADIC";
  } else {
    jt = "PERIODIC";
  }

  sim_context_write_queue_info(c);

  fprintf(c->log_file, "%lf %s_JOB_%s ", sim_context_get_current_time(c), jt, acc);
  sim_job_print(job, c->log_file);
  fprintf(c->log_file, "\n");

  fprintf(c->job_file, "%lf %s_JOB_%s # ", sim_context_get_current_time(c), jt, acc);
  sim_job_print(job, c->job_file);
  fprintf(c->job_file, "\n");
}

void sim_context_inform_timer_interrupt(sim_context_t* c) {
  c->num_timer_interrupts++;

  sim_context_write_queue_info(c);

  fprintf(c->log_file, "%lf TIMER\n", sim_context_get_current_time(c));
}


void sim_context_dispatch_event(sim_context_t* c, sim_event_t* e) {
  sim_event_dispatch(e);
  sim_event_complete(e);
  // the dispatcher owns the executing event and frees it here
  e->state = SIM_EVENT_NEW;
  free(e);
}

double sim_context_get_current_time(sim_context_t* c) {
  return c->event_queue.curtime;
}

sim_event_t* sim_context_get_next_event(sim_context_t* context) {
  return sim_event_queue_get_earliest_event(&context->event_queue);
}
