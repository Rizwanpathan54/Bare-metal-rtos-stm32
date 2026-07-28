#include <stdint.h>
#include "os.h"
#include "osal.h"     /* NEW */
#include "task.h"

/*
 * Lab 8 schedulability worksheet — fixed-priority (RMS), n = 3.
 * Priorities are rate-monotonic: shortest period gets the highest number.
 *
 *   Task     prio   C (ms)   T = D (ms)   U = C/T
 *   high      2      1000       4000       0.250
 *   medium    1      2000       9000       0.222
 *   low       0      3000      15000       0.200
 *                                          -----
 *                                   total  0.672
 *
 * Liu & Layland bound for n = 3: 3(2^(1/3) - 1) = 0.780.
 * 0.672 < 0.780, so the set is schedulable under RMS by the
 * utilization test alone.
 *
 * Response-time analysis, R = C + sum over hp(i) of ceil(R/Tj)*Cj.
 * There is no blocking term: this kernel has no mutexes, semaphores or
 * queues, so a task can only ever be delayed by higher-priority
 * preemption, never by priority inversion (B = 0).
 *
 *   high   : R = 1000                                    <=  4000  OK
 *   medium : R = 2000 + ceil(R/4000)*1000        -> 3000 <=  9000  OK
 *   low    : R = 3000 + ceil(R/4000)*1000
 *                   + ceil(R/9000)*2000          -> 7000 <= 15000  OK
 *
 * Every task meets its deadline with margin; the leftover 32.8% of CPU
 * is absorbed by the idle task, which is what os_cpu_load() measures.
 */

#define TASK_HIGH_C_MS    1000UL
#define TASK_HIGH_T_MS    4000UL

#define TASK_MEDIUM_C_MS  2000UL
#define TASK_MEDIUM_T_MS  9000UL

#define TASK_LOW_C_MS     3000UL
#define TASK_LOW_T_MS     15000UL

static void busy_wait_ms(uint32_t ms)
{
    uint32_t consumed = 0UL;
    uint32_t last     = osal_time_ms();        /* CHANGED from os_time_ms() */

    while (consumed < ms) {
        uint32_t now = osal_time_ms();         /* CHANGED from os_time_ms() */
        if (now != last) {
            consumed++;
            last = now;
        }
        __asm volatile ("nop");
    }
}

void task_high(void)
{
    uint32_t next_release = 0UL;
    while (1) {
        busy_wait_ms(TASK_HIGH_C_MS);
        next_release += TASK_HIGH_T_MS;
        osal_delay_until(next_release);        /* CHANGED from os_delay_until() */
    }
}

void task_medium(void)
{
    uint32_t next_release = 0UL;
    while (1) {
        busy_wait_ms(TASK_MEDIUM_C_MS);
        next_release += TASK_MEDIUM_T_MS;
        osal_delay_until(next_release);        /* CHANGED from os_delay_until() */
    }
}

void task_low(void)
{
    uint32_t next_release = 0UL;
    while (1) {
        busy_wait_ms(TASK_LOW_C_MS);
        next_release += TASK_LOW_T_MS;
        osal_delay_until(next_release);        /* CHANGED from os_delay_until() */
    }
}
