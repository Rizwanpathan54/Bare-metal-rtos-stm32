#ifndef UART_H_
#define UART_H_

#include <stdint.h>

/*
 * uart.h — register-level USART2 driver  (origin: Lab 3)
 *
 * Lab 3 deliverable: MMIO / volatile discipline and register-level
 * peripheral access. This is the transmit path used by the kernel
 * trace exporter (trace.c) through the BSP.
 *
 * Board wiring: PA2 = USART2_TX (AF7) -> ST-Link virtual COM port.
 * Format: 115200 8N1, polled (no interrupts, no DMA).
 *
 * Layering note: portable kernel code never calls these directly.
 * os.c/task.c -> osal.*, trace.c -> bsp_uart_* -> uart2_* -> registers.
 */

void uart2_init(void);
void uart2_putc(char c);
void uart2_puts(const char *s);
void uart2_print_hex(uint8_t val);

#endif /* UART_H_ */
