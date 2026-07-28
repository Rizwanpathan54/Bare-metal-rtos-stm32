/*
 * sem.c — Blocking semaphore implementation
 *
 * Reuses existing kernel infrastructure:
 *   os_ready_queue_add()    — os.c
 *   os_ready_queue_remove() — os.c (public wrapper added for Lab 9)
 *   osal_irq_disable/enable — osal.c
 *   osal_pend_context_switch— osal.c
 *   current_tcb             — extern from os.c
 *
 * Atomicity mechanism:
 *   osal_irq_disable/enable forms a bounded critical section.
 *   This protects the count check and state transition as a
 *   single atomic operation — no SysTick or context switch
 *   can occur between reading count==0 and blocking the task.
 *   On a single-core MCU this is equivalent to LDREX/STREX
 *   and is the preferred approach for kernel critical sections.
 */
#include <stddef.h>
#include "sem.h"
#include "osal.h"
#include "os.h"

/* -----------------------------------------------------------------------
 * blocked_list_insert
 *
 * Insert TCB into blocked list in descending priority order.
 * sem_signal() always wakes the highest-priority waiter first.
 * ----------------------------------------------------------------------- */
static void blocked_list_insert(sem_t *sem, os_tcb_t *tcb)
{
    tcb->next = NULL;

    if (sem->blocked_list == NULL) {
        sem->blocked_list = tcb;
        return;
    }

    if (tcb->priority > sem->blocked_list->priority) {
        tcb->next         = sem->blocked_list;
        sem->blocked_list = tcb;
        return;
    }

    os_tcb_t *prev = sem->blocked_list;
    while ((prev->next != NULL) &&
           (prev->next->priority >= tcb->priority)) {
        prev = prev->next;
    }
    tcb->next  = prev->next;
    prev->next = tcb;
}

/* -----------------------------------------------------------------------
 * sem_init
 * ----------------------------------------------------------------------- */
void sem_init(sem_t *sem, uint32_t initial_count)
{
    sem->count        = initial_count;
    sem->blocked_list = NULL;
}

/* -----------------------------------------------------------------------
 * sem_wait  (P / take / acquire)
 *
 * count > 0 : decrement and return immediately.
 * count == 0: block calling task on this semaphore's blocked list.
 * ----------------------------------------------------------------------- */
void sem_wait(sem_t *sem)
{
    osal_irq_disable();

    if (sem->count > 0UL) {
        sem->count--;
        osal_irq_enable();
        return;
    }

    /* count == 0 — block calling task */
    current_tcb->state   = TASK_STATE_BLOCKED;
    current_tcb->timeout = 0UL;   /* blocked indefinitely, not by timeout */

    blocked_list_insert(sem, current_tcb);
    os_ready_queue_remove(current_tcb);

    osal_pend_context_switch();
    osal_irq_enable();
}

/* -----------------------------------------------------------------------
 * sem_signal  (V / give / release)
 *
 * Blocked task waiting: wake highest-priority waiter.
 * Nobody waiting: increment count.
 * ----------------------------------------------------------------------- */
void sem_signal(sem_t *sem)
{
    osal_irq_disable();

    if (sem->blocked_list != NULL) {
        os_tcb_t *tcb     = sem->blocked_list;
        sem->blocked_list  = tcb->next;
        tcb->next          = NULL;

        os_ready_queue_add(tcb);

        if ((current_tcb == NULL) ||
            (tcb->priority > current_tcb->priority)) {
            osal_pend_context_switch();
        }
    } else {
        sem->count++;
    }

    osal_irq_enable();
}

/* -----------------------------------------------------------------------
 * sem_signal_from_isr
 *
 * Call from ISR context where interrupts are already masked.
 * Does not call osal_irq_disable/enable.
 * ----------------------------------------------------------------------- */
void sem_signal_from_isr(sem_t *sem)
{
    if (sem->blocked_list != NULL) {
        os_tcb_t *tcb     = sem->blocked_list;
        sem->blocked_list  = tcb->next;
        tcb->next          = NULL;

        os_ready_queue_add(tcb);
        osal_pend_context_switch();
    } else {
        sem->count++;
    }
}
