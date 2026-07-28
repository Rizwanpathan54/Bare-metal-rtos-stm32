/*
 * producer_consumer.c — Lab 9 semaphore demonstration
 *
 * producer_task (priority 1):
 *   Produces one item every 3000 ms. Increments shared_data
 *   then calls sem_signal() to unblock the consumer.
 *
 * consumer_task (priority 0):
 *   Blocks on sem_wait() at the top of every iteration.
 *   Only proceeds when producer signals. Simulates 1000 ms
 *   of processing after each wakeup.
 *
 * Semaphore starts locked (count=0). Consumer blocks
 * immediately at startup until producer first signals.
 *
 * GDB verification:
 *   data_sem.count        — 0 when consumer is blocked
 *   data_sem.blocked_list — non-NULL when consumer is waiting
 *   shared_data           — increments each production cycle
 *   current_tcb->priority — shows which task owns CPU
 */

#include <stdint.h>
#include "os.h"
#include "osal.h"
#include "producer_consumer.h"

sem_t             data_sem;
volatile uint32_t shared_data = 0UL;

/* -----------------------------------------------------------------------
 * producer_task — priority 1
 * ----------------------------------------------------------------------- */
void producer_task(void)
{
    uint32_t next_release = 0UL;

    /* Initialise semaphore locked.
       producer_task runs first (priority 1 > priority 0)
       so sem_init executes before consumer_task starts.  */
    sem_init(&data_sem, 0UL);

    while (1) {
        /* 1000 ms of production work */
        uint32_t end = osal_time_ms() + 1000UL;
        while ((int32_t)(end - (int32_t)osal_time_ms()) > 0) {
            __asm volatile ("nop");
        }

        /* Produce one item */
        shared_data++;

        /* Wake consumer */
        sem_signal(&data_sem);

        /* Sleep until next period */
        next_release += 3000UL;
        osal_delay_until(next_release);
    }
}

/* -----------------------------------------------------------------------
 * consumer_task — priority 0
 * ----------------------------------------------------------------------- */
void consumer_task(void)
{
    while (1) {
        /* Block until producer signals.
           GDB breakpoint here to observe blocked state:
             data_sem.blocked_list → points to consumer TCB
             current_tcb->priority → switches to producer    */
        sem_wait(&data_sem);

        /* 1000 ms of processing */
        uint32_t end = osal_time_ms() + 1000UL;
        while ((int32_t)(end - (int32_t)osal_time_ms()) > 0) {
            __asm volatile ("nop");
        }
    }
}
