#ifndef BSP_H_
#define BSP_H_

#include <stdint.h>

/*
 * bsp.h — Board Support Package for STM32L432KC   (origin: Lab 8)
 *
 * Contains all board-specific register addresses and
 * hardware initialization functions.
 * To port to a different MCU, only bsp.h/bsp.c and the
 * peripheral drivers (uart.c, i2c.c) need to change.
 */

/* SysTick registers */
#define BSP_SYST_CSR  (*((volatile uint32_t *)0xE000E010UL))
#define BSP_SYST_RVR  (*((volatile uint32_t *)0xE000E014UL))
#define BSP_SYST_CVR  (*((volatile uint32_t *)0xE000E018UL))

/* System handler priority register 3 */
#define BSP_SHPR3     (*((volatile uint32_t *)0xE000ED20UL))

/* Clock and tick configuration */
#define BSP_CORE_CLOCK_HZ   4000000UL   /* 4 MHz MSI default */
#define BSP_TICK_RATE_HZ    1000UL      /* 1 ms tick         */
#define BSP_SYSTICK_RELOAD  ((BSP_CORE_CLOCK_HZ / BSP_TICK_RATE_HZ) - 1UL)

/* BSP API */
void bsp_systick_init(void);
void bsp_pendsv_priority_set(void);
void bsp_uart_init(void);
void bsp_uart_putc(char c);

#endif /* BSP_H_ */
