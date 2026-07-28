#include <stdint.h>
#include "trace.h"
#include "bsp.h"

static trace_record_t trace_buffer[TRACE_BUFFER_SIZE];
volatile uint32_t trace_count = 0;
volatile uint32_t trace_dropped = 0;
volatile uint32_t trace_exported = 0;

static volatile uint32_t trace_enabled = 0;

extern volatile uint32_t os_tick_count;

static void trace_write(const char *s)
{
    while (*s != '\0') {
        bsp_uart_putc(*s++);
    }
}

static void trace_write_u32(uint32_t value)
{
    char buf[10];
    uint32_t i = 0;

    if (value == 0UL) {
        bsp_uart_putc('0');
        return;
    }

    while (value > 0UL) {
        buf[i++] = (char)('0' + (value % 10UL));
        value /= 10UL;
    }

    while (i > 0UL) {
        bsp_uart_putc(buf[--i]);
    }
}

static const char *event_name(uint32_t event)
{
    switch (event) {
    case TRACE_EVENT_FIRST_LAUNCH:    return "FIRST_LAUNCH";
    case TRACE_EVENT_CONTEXT_SWITCH:  return "CONTEXT_SWITCH";
    case TRACE_EVENT_PREEMPT:         return "PREEMPT";
    case TRACE_EVENT_READY:           return "READY";
    case TRACE_EVENT_BLOCKED:         return "BLOCKED";
    case TRACE_EVENT_IDLE_ENTER:      return "IDLE_ENTER";
    case TRACE_EVENT_IDLE_EXIT:       return "IDLE_EXIT";
    default:                          return "UNKNOWN";
    }
}

static const char *task_name(uint32_t task_id)
{
    switch (task_id) {
    case 0UL: return "IDLE";
    case 1UL: return "LOW";
    case 2UL: return "MEDIUM";
    case 3UL: return "HIGH";
    default:  return "TASK";
    }
}

static uint32_t task_id_from_tcb(const os_tcb_t *tcb)
{
    if (tcb == 0) {
        return 0UL;
    }

    return tcb->priority + 1UL;
}

void trace_init(void)
{
    trace_count = 0UL;
    trace_dropped = 0UL;
    trace_exported = 0UL;
    trace_enabled = 1UL;

    bsp_uart_init();
}

void trace_record(trace_event_t event, const os_tcb_t *tcb)
{
    trace_record_task(event, task_id_from_tcb(tcb), (tcb != 0) ? tcb->priority : 0UL);
}

void trace_record_task(trace_event_t event, uint32_t task_id, uint32_t priority)
{
    uint32_t index;

    if (trace_enabled == 0UL) {
        return;
    }

    index = trace_count;
    if (index >= TRACE_BUFFER_SIZE) {
        trace_dropped++;
        return;
    }

    trace_buffer[index].tick = os_tick_count;
    trace_buffer[index].event = (uint32_t)event;
    trace_buffer[index].task_id = task_id;
    trace_buffer[index].priority = priority;
    trace_count = index + 1UL;
}

void trace_export_csv(void)
{
    uint32_t i;

    if (trace_exported != 0UL) {
        return;
    }

    trace_enabled = 0UL;
    trace_exported = 1UL;

    trace_write("tick,event,task,priority\r\n");

    for (i = 0UL; i < trace_count; i++) {
        trace_write_u32(trace_buffer[i].tick);
        bsp_uart_putc(',');
        trace_write(event_name(trace_buffer[i].event));
        bsp_uart_putc(',');
        trace_write(task_name(trace_buffer[i].task_id));
        bsp_uart_putc(',');
        trace_write_u32(trace_buffer[i].priority);
        trace_write("\r\n");
    }

    trace_write("# dropped,");
    trace_write_u32(trace_dropped);
    trace_write("\r\n");
}

void trace_poll_export(void)
{
    if ((trace_exported == 0UL) && (os_tick_count >= TRACE_CAPTURE_TICKS)) {
        trace_export_csv();
    }
}
