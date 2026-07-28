#ifndef SEM_H_
#define SEM_H_

#include <stdint.h>
#include "os.h"

/*
 * sem.h — Blocking semaphore
 *
 * Atomicity is achieved via osal_irq_disable/enable
 * bounded critical sections — appropriate for a
 * single-core Cortex-M4 RTOS.
 *
 * Binary semaphore:   sem_init(sem, 1)
 * Locked semaphore:   sem_init(sem, 0)  ← producer-consumer
 * Counting semaphore: sem_init(sem, N)
 */

typedef struct {
    volatile uint32_t  count;
    os_tcb_t          *blocked_list;
} sem_t;

void sem_init          (sem_t *sem, uint32_t initial_count);
void sem_wait          (sem_t *sem);
void sem_signal        (sem_t *sem);
void sem_signal_from_isr(sem_t *sem);

#endif /* SEM_H_ */
