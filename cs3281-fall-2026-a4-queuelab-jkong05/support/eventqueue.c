/*
 *  Queueing/Scheduling Lab
 *
 *  Copyright (c) 2022 Peter Dinda, Branden Ghena
 *  Copyright (c) 2026 Mohammad Kavousi
 *
 *  Original Queuesim tool is Copyright (c) 2005 Peter Dinda
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "event.h"
#include "eventqueue.h"


// control debugging prints throughout this file
#if DEBUG_EVENT_QUEUE
#define DEBUG(fmt, args...) DEBUG_PRINT("eventqueue: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("eventqueue: " fmt, ##args)
#define INFO(fmt, args...)  INFO_PRINT("eventqueue: " fmt, ##args)


/* Public functions */

void sim_event_queue_init(sim_event_queue_t* eq) {
  memset(eq, 0, sizeof(*eq));

  INIT_LIST_HEAD(&eq->list);
}

void sim_event_queue_post(sim_event_queue_t* eq, sim_event_t* e) {
  if (e->state == SIM_EVENT_PENDING) {
    ERROR("event %lu is already in the event queue\n", e->id);
    return;
  }
  if (e->state == SIM_EVENT_EXECUTING) {
    ERROR("refusing to re-post event %lu while it is executing\n", e->id);
    return;
  }
  if (e->timestamp < eq->curtime) {
    ERROR("event %lu is posted for time %lf, which is in the past (now %lf)\n",
          e->id, e->timestamp, eq->curtime);
  }

  e->state = SIM_EVENT_PENDING;

  // Two common cases are O(1): a workload loaded in time order appends at
  // the tail, and an event a scheduler posts for the near future belongs
  // close to the head. The event goes after every event with a timestamp
  // <= its own, which keeps events with equal timestamps in posting order.
  if (list_empty(&eq->list)) {
    list_add(&e->node, &eq->list);
    return;
  }
  sim_event_t* last = list_entry(eq->list.prev, sim_event_t, node);
  if (last->timestamp <= e->timestamp) {
    list_add_tail(&e->node, &eq->list);
    return;
  }
  struct list_head* cur;
  list_for_each(cur, &eq->list) {
    sim_event_t* cur_event = list_entry(cur, sim_event_t, node);
    if (e->timestamp < cur_event->timestamp) {
      list_add_tail(&e->node, cur);
      return;
    }
  }
  list_add_tail(&e->node, &eq->list);
}

void sim_event_queue_delete(sim_event_queue_t* eq, sim_event_t* e) {
  if (e->state != SIM_EVENT_PENDING) {
    ERROR("event %lu is not in the event queue (it is %s)\n", e->id,
          e->state == SIM_EVENT_EXECUTING ? "executing" : "not posted");
    return;
  }
  list_del_init(&e->node);
  e->state = SIM_EVENT_NEW;
}

void sim_event_queue_cancel(sim_event_queue_t* eq, sim_event_t* e) {
  if (e->state == SIM_EVENT_EXECUTING) {
    ERROR("refusing to cancel event %lu: it is the event currently being handled, "
          "and the dispatcher will free it\n", e->id);
    return;
  }
  if (e->state == SIM_EVENT_PENDING) {
    sim_event_queue_delete(eq, e);
  }
  sim_event_destroy(e);
}

void sim_event_queue_update(sim_event_queue_t* eq, sim_event_t* e) {
  sim_event_queue_delete(eq, e);
  sim_event_queue_post(eq, e);
}

bool sim_event_queue_has_arrival_at(sim_event_queue_t* eq, double time) {
  struct list_head* cur;
  list_for_each(cur, &eq->list) {
    sim_event_t* cur_event = list_entry(cur, sim_event_t, node);
    if (cur_event->timestamp > time) {
      // the list is sorted by time, so nothing later can match
      return false;
    }
    if (sim_event_is_arrival(cur_event)) {
      return true;
    }
  }
  return false;
}

void sim_event_queue_print(sim_event_queue_t* eq, FILE* f) {
  fprintf(f, "event queue curtime %lf, events follow:\n", eq->curtime);
  struct list_head* cur;
  list_for_each(cur, &eq->list) {
    sim_event_t* cur_event = list_entry(cur, sim_event_t, node);
    sim_event_print(cur_event, f);
    fprintf(f, "\n");
  }
}

sim_event_t* sim_event_queue_get_earliest_event(sim_event_queue_t* eq) {
  if (list_empty(&eq->list)) {
    return NULL;
  } else {
    sim_event_t* cur_event = list_entry(eq->list.next, sim_event_t, node);
    list_del_init(eq->list.next);
    cur_event->state = SIM_EVENT_EXECUTING;
    eq->curtime = cur_event->timestamp;
    return cur_event;
  }
}
