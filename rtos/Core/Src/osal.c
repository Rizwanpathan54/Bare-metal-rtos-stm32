/*
 * osal.c — OS Abstraction Layer for STM32L432KC
 *
 * Wraps Cortex-M4 specific instructions and register
 * accesses behind a portable interface.
 *
 * Portability benefit: if this RTOS is moved to a
 * different MCU (e.g. STM32F4 or RP2040), only
 * bsp.c and osal.c need updating. os.c, task.c,
 * and context_switch.s remain untouched.
 */

#include "osal.h"
#include "os.h"

/* ICSR — Interrupt Control and State Register
 * Bit 28 = PENDSVSET — pend PendSV exception        */
#define OSAL_ICSR  (*((volatile uint32_t *)0xE000ED04UL))

/*
 * osal_irq_disable
 * Disables all maskable interrupts using CPSID.
 * Used to protect critical sections in the kernel.
 */
void osal_irq_disable(void)
{
    __asm volatile ("cpsid i" ::: "memory");
}

/*
 * osal_irq_enable
 * Re-enables maskable interrupts using CPSIE.
 */
void osal_irq_enable(void)
{
    __asm volatile ("cpsie i" ::: "memory");
}

/*
 * osal_pend_context_switch
 * Requests a context switch by setting the PendSV bit
 * in ICSR. PendSV fires after all higher-priority
 * exceptions complete.
 * DSB/ISB barriers ensure the write is visible to
 * the processor pipeline immediately.
 */
void osal_pend_context_switch(void)
{
    OSAL_ICSR |= (1UL << 28);
    __asm volatile ("dsb");
    __asm volatile ("isb");
}

/*
 * osal_time_ms
 * Returns current OS tick count in milliseconds.
 */
uint32_t osal_time_ms(void)
{
    return os_time_ms();
}

/*
 * osal_delay
 * Blocks calling task for specified number of ticks.
 */
void osal_delay(uint32_t ticks)
{
    os_delay(ticks);
}

/*
 * osal_delay_until
 * Blocks calling task until absolute tick value.
 * Used for periodic task implementation.
 */
void osal_delay_until(uint32_t wake_tick)
{
    os_delay_until(wake_tick);
}
