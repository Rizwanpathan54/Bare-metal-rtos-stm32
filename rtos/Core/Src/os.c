#include <stdint.h>
#include <stddef.h>
#include "os.h"
#include "bsp.h"      /* NEW — replaces register defines */
#include "osal.h"     /* NEW — replaces irq_disable/enable and pend_context_switch */
#include "trace.h"

extern void os_start_first_task(void);

/* ICSR still needed here for pend_context_switch
   — moved to osal.c after refactor               */
#define PENDSVSET       (1UL << 28)
#define IDLE_STACK_SIZE 128UL

volatile uint32_t  ready_bitmap                  = 0;
volatile uint32_t  os_tick_count                 = 0;
volatile uint32_t  os_idle_count                 = 0;
os_tcb_t          *ready_queues[OS_MAX_PRIORITY] = { NULL };
os_tcb_t          *current_tcb                   = NULL;

static os_tcb_t   *all_tasks[OS_MAX_TASKS];
static uint32_t    task_count                    = 0;
static uint32_t    idle_stack[IDLE_STACK_SIZE];
static os_tcb_t    idle_tcb;

static void idle_task(void)
{
    while (1) {
        os_idle_count++;
        trace_poll_export();
        __asm volatile ("nop");
    }
}

/* REMOVED — now in osal.c */
/* static void irq_disable(void) { ... } */
/* static void irq_enable(void)  { ... } */
/* static void pend_context_switch(void) { ... } */

static void ready_queue_remove(os_tcb_t *tcb)
{
    uint32_t   prio = tcb->priority;
    os_tcb_t  *prev = NULL;
    os_tcb_t  *node = ready_queues[prio];

    while (node != NULL) {
        if (node == tcb) {
            if (prev == NULL) {
                ready_queues[prio] = node->next;
            } else {
                prev->next = node->next;
            }
            node->next = NULL;
            if (ready_queues[prio] == NULL) {
                ready_bitmap &= ~(1UL << prio);
            }
            return;
        }
        prev = node;
        node = node->next;
    }
}

void os_task_stack_init(os_tcb_t *tcb,
                        uint32_t *stack_base,
                        uint32_t  size,
                        void    (*task_entry)(void))
{
    uint32_t *sp = &stack_base[size];

    *(--sp) = 0x01000000UL;
    *(--sp) = (uint32_t)task_entry;
    *(--sp) = 0xFFFFFFFDUL;
    *(--sp) = 0x12121212UL;
    *(--sp) = 0x03030303UL;
    *(--sp) = 0x02020202UL;
    *(--sp) = 0x01010101UL;
    *(--sp) = 0x00000000UL;
    *(--sp) = 0x11111111UL;
    *(--sp) = 0x10101010UL;
    *(--sp) = 0x09090909UL;
    *(--sp) = 0x08080808UL;
    *(--sp) = 0x07070707UL;
    *(--sp) = 0x06060606UL;
    *(--sp) = 0x05050505UL;
    *(--sp) = 0x04040404UL;

    tcb->sp       = sp;
    tcb->state    = TASK_STATE_READY;
    tcb->priority = 0;
    tcb->timeout  = 0;
    tcb->next     = NULL;

    if (task_count < OS_MAX_TASKS) {
        all_tasks[task_count++] = tcb;
    }
}

void os_ready_queue_add(os_tcb_t *tcb)
{
    uint32_t prio = tcb->priority;

    if (prio >= OS_MAX_PRIORITY) {
        return;
    }

    ready_queue_remove(tcb);

    tcb->state = TASK_STATE_READY;
    tcb->next  = NULL;

    if (ready_queues[prio] == NULL) {
        ready_queues[prio] = tcb;
    } else {
        os_tcb_t *tail = ready_queues[prio];
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = tcb;
    }

    ready_bitmap |= (1UL << prio);
    trace_record(TRACE_EVENT_READY, tcb);
}

void os_select_next_task(void)
{
    os_tcb_t *old_tcb    = current_tcb;
    uint8_t   first_launch = (old_tcb == NULL) ? 1U : 0U;

    if ((old_tcb == &idle_tcb) && (ready_bitmap != 0UL)) {
        trace_record_task(TRACE_EVENT_IDLE_EXIT, 0UL, 0UL);
    }

    if ((old_tcb != NULL) &&
        (old_tcb != &idle_tcb) &&
        (old_tcb->state == TASK_STATE_RUNNING)) {

        if (ready_bitmap == 0UL) {
            return;
        }

        uint32_t highest_ready = 31UL - (uint32_t)__builtin_clz(ready_bitmap);

        if (old_tcb->priority >= highest_ready) {
            return;
        }

        trace_record(TRACE_EVENT_PREEMPT, old_tcb);
        old_tcb->state = TASK_STATE_READY;
        os_ready_queue_add(old_tcb);
    } else {
        /* trace_off removed — no GPIO in os.c after refactor */
    }

    if (ready_bitmap == 0UL) {
        idle_tcb.state = TASK_STATE_RUNNING;
        current_tcb    = &idle_tcb;
        trace_record_task(TRACE_EVENT_IDLE_ENTER, 0UL, 0UL);
        return;
    }

    uint32_t  highest_prio = 31UL - (uint32_t)__builtin_clz(ready_bitmap);
    os_tcb_t *next         = ready_queues[highest_prio];

    ready_queue_remove(next);
    next->state = TASK_STATE_RUNNING;
    current_tcb = next;

    trace_record(first_launch ? TRACE_EVENT_FIRST_LAUNCH
                              : TRACE_EVENT_CONTEXT_SWITCH,
                 current_tcb);
}

void os_delay(uint32_t ticks)
{
    if ((ticks == 0UL) || (current_tcb == NULL)) {
        return;
    }

    osal_irq_disable();                        /* CHANGED from irq_disable() */
    current_tcb->timeout = ticks;
    trace_record(TRACE_EVENT_BLOCKED, current_tcb);
    current_tcb->state = TASK_STATE_BLOCKED;
    ready_queue_remove(current_tcb);
    osal_pend_context_switch();                /* CHANGED from pend_context_switch() */
    osal_irq_enable();                         /* CHANGED from irq_enable() */
}

void os_delay_until(uint32_t wake_tick)
{
    uint32_t now = os_tick_count;

    if (((int32_t)(wake_tick - now) <= 0) || (current_tcb == NULL)) {
        return;
    }

    os_delay(wake_tick - now);
}

uint32_t os_time_ms(void)
{
    return os_tick_count;
}

uint32_t os_cpu_load(void)
{
    static uint32_t last_idle  = 0;
    static uint32_t last_ticks = 0;

    uint32_t idle_delta = os_idle_count - last_idle;
    uint32_t tick_delta = os_tick_count - last_ticks;

    last_idle  = os_idle_count;
    last_ticks = os_tick_count;

    if (tick_delta == 0UL) return 0UL;

    uint32_t idle_per_tick     = idle_delta / tick_delta;
    uint32_t max_idle_per_tick = 500UL;

    if (idle_per_tick >= max_idle_per_tick) return 0UL;

    return 100UL - ((idle_per_tick * 100UL) / max_idle_per_tick);
}

void SysTick_Handler(void)
{
    os_tick_count++;

    uint8_t need_switch = 0;

    for (uint32_t i = 0; i < task_count; i++) {
        os_tcb_t *tcb = all_tasks[i];

        if ((tcb->state == TASK_STATE_BLOCKED) && (tcb->timeout > 0UL)) {
            tcb->timeout--;
            if (tcb->timeout == 0UL) {
                os_ready_queue_add(tcb);
                if ((current_tcb == NULL) ||
                    (current_tcb == &idle_tcb) ||
                    (tcb->priority > current_tcb->priority)) {
                    need_switch = 1;
                }
            }
        }
    }

    if (need_switch) {
        osal_pend_context_switch();            /* CHANGED from pend_context_switch() */
    }
}

void os_start(void)
{
    uint32_t *sp = &idle_stack[IDLE_STACK_SIZE];

    *(--sp) = 0x01000000UL;
    *(--sp) = (uint32_t)idle_task;
    *(--sp) = 0xFFFFFFFDUL;
    *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL;
    *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL;
    *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL; *(--sp) = 0UL;
    *(--sp) = 0UL;

    idle_tcb.sp       = sp;
    idle_tcb.state    = TASK_STATE_READY;
    idle_tcb.priority = 0;
    idle_tcb.timeout  = 0;
    idle_tcb.next     = NULL;

    bsp_pendsv_priority_set();                 /* CHANGED — was inline SHPR3 write */
    bsp_systick_init();                        /* CHANGED — was inline SYST_* writes */

    os_select_next_task();
    os_start_first_task();

    while (1) { }
}
void os_ready_queue_remove(os_tcb_t *tcb)
{
    ready_queue_remove(tcb);
}
