#ifndef TRACE_H_
#define TRACE_H_

#include <stdint.h>
#include "os.h"

#define TRACE_CAPTURE_TICKS 20000UL
#define TRACE_BUFFER_SIZE   512UL

typedef enum {
    TRACE_EVENT_FIRST_LAUNCH = 0,
    TRACE_EVENT_CONTEXT_SWITCH,
    TRACE_EVENT_PREEMPT,
    TRACE_EVENT_READY,
    TRACE_EVENT_BLOCKED,
    TRACE_EVENT_IDLE_ENTER,
    TRACE_EVENT_IDLE_EXIT,
} trace_event_t;

typedef struct {
    uint32_t tick;
    uint32_t event;
    uint32_t task_id;
    uint32_t priority;
} trace_record_t;

extern volatile uint32_t trace_count;
extern volatile uint32_t trace_dropped;
extern volatile uint32_t trace_exported;

void trace_init(void);
void trace_record(trace_event_t event, const os_tcb_t *tcb);
void trace_record_task(trace_event_t event, uint32_t task_id, uint32_t priority);
void trace_poll_export(void);
void trace_export_csv(void);

#endif /* TRACE_H_ */
