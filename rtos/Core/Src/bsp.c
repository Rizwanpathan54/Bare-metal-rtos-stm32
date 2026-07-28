/*
 * bsp.c — Board Support Package for STM32L432KC   (origin: Lab 8)
 *
 * All board-specific hardware initialization lives here.
 * Portable kernel code (os.c, task.c) never touches
 * hardware registers directly after this refactor.
 *
 * The USART2 register sequence that Lab 8 kept inline here now lives
 * in its own driver module, uart.c, which is where it was first
 * written in Lab 3. bsp_uart_init/bsp_uart_putc are the BSP-facing
 * names the kernel trace exporter binds to, so trace.c is unchanged.
 */

#include "bsp.h"
#include "uart.h"

/*
 * bsp_systick_init
 *
 * Configures SysTick timer for 1 ms periodic interrupt.
 * At 4 MHz MSI: reload = (4000000 / 1000) - 1 = 3999
 *
 * SYST_CSR bits:
 *   bit 0 = ENABLE    — start counting
 *   bit 1 = TICKINT   — assert exception on reaching 0
 *   bit 2 = CLKSOURCE — use processor clock
 */
void bsp_systick_init(void)
{
    BSP_SYST_RVR = BSP_SYSTICK_RELOAD;
    BSP_SYST_CVR = 0UL;
    BSP_SYST_CSR = (1UL << 2) | (1UL << 1) | (1UL << 0);
}

/*
 * bsp_pendsv_priority_set
 *
 * Sets PendSV and SysTick to the lowest possible
 * exception priority (0xFF) so PendSV never preempts
 * a real ISR and SysTick does not preempt PendSV
 * mid context-switch.
 *
 * SHPR3 bits [23:16] = PendSV  priority
 * SHPR3 bits [31:24] = SysTick priority
 */
void bsp_pendsv_priority_set(void)
{
    BSP_SHPR3 = (BSP_SHPR3 & ~((0xFFUL << 16) | (0xFFUL << 24))) |
                (0xFFUL << 16) | (0xFFUL << 24);
}

/*
 * bsp_uart_init
 *
 * Configures the NUCLEO-L432KC virtual COM port transmit pin:
 *   PA2 = USART2_TX, alternate function AF7.
 */
void bsp_uart_init(void)
{
    uart2_init();
}

void bsp_uart_putc(char c)
{
    uart2_putc(c);
}
