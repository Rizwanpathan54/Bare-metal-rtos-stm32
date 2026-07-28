#ifndef OSAL_H_
#define OSAL_H_

#include <stdint.h>

/*
 * osal.h — OS Abstraction Layer
 *
 * Provides a portable API for interrupt control and
 * context switch requests. Task code and kernel code
 * call these instead of touching hardware registers
 * directly. On a different platform only osal.c changes.
 */

/* Interrupt control */
void osal_irq_disable(void);
void osal_irq_enable(void);

/* Request a context switch via PendSV */
void osal_pend_context_switch(void);

/* Time and delay */
uint32_t osal_time_ms(void);
void     osal_delay(uint32_t ticks);
void     osal_delay_until(uint32_t wake_tick);

#endif /* OSAL_H_ */
