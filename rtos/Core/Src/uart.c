/*
 * uart.c — register-level USART2 driver  (origin: Lab 3)
 *
 * Register programming sequence is the one carried from Lab 3
 * through Labs 6 and 8:
 *   GPIOA clock -> PA2 alternate function -> PA2 AF7 ->
 *   USART2 clock -> BRR -> TE -> UE
 *
 * MMIO correctness notes (Lab 3 one-page note, in code form):
 *
 *  - Every register is reached through a `volatile uint32_t *`, so the
 *    compiler may not cache, reorder or eliminate any access. Dropping
 *    volatile would let the TXE poll below be hoisted out of the loop
 *    and spin forever on a stale value.
 *
 *  - Read-modify-write is used wherever the register holds bits owned by
 *    other peripherals or other pins, e.g.
 *        GPIOA_MODER &= ~(3UL << (2*2));   clear PA2 mode field only
 *        GPIOA_MODER |=  (2UL << (2*2));   then set it to AF
 *    A blind `=` here would reset every other pin on port A.
 *
 *  - Register side-effect hazard avoided: USART2_CR1 is written with a
 *    plain `= 0` *before* the pin/baud setup and only then given its
 *    final value. Writing BRR while UE=1 is ignored by the hardware, so
 *    the peripheral is deliberately left disabled across the whole
 *    configuration sequence and enabled exactly once at the end.
 *
 *  - Polling vs interrupt: this driver polls TXE because it is only used
 *    by the trace exporter, which runs in the idle task after the
 *    measurement window has closed. Polling there costs nothing the
 *    system needs; an interrupt-driven TX would add an ISR that could
 *    perturb the very scheduling timings the trace is recording.
 */

#include <stdint.h>
#include "uart.h"

#define RCC_BASE       0x40021000UL
#define GPIOA_BASE     0x48000000UL
#define USART2_BASE    0x40004400UL

#define RCC_AHB2ENR    (*(volatile uint32_t *)(RCC_BASE + 0x4CUL))
#define RCC_APB1ENR1   (*(volatile uint32_t *)(RCC_BASE + 0x58UL))

#define GPIOA_MODER    (*(volatile uint32_t *)(GPIOA_BASE + 0x00UL))
#define GPIOA_OTYPER   (*(volatile uint32_t *)(GPIOA_BASE + 0x04UL))
#define GPIOA_OSPEEDR  (*(volatile uint32_t *)(GPIOA_BASE + 0x08UL))
#define GPIOA_PUPDR    (*(volatile uint32_t *)(GPIOA_BASE + 0x0CUL))
#define GPIOA_AFRL     (*(volatile uint32_t *)(GPIOA_BASE + 0x20UL))

#define USART2_CR1     (*(volatile uint32_t *)(USART2_BASE + 0x00UL))
#define USART2_BRR     (*(volatile uint32_t *)(USART2_BASE + 0x0CUL))
#define USART2_ISR     (*(volatile uint32_t *)(USART2_BASE + 0x1CUL))
#define USART2_TDR     (*(volatile uint32_t *)(USART2_BASE + 0x28UL))

#define RCC_AHB2ENR_GPIOAEN   (1UL << 0)
#define RCC_APB1ENR1_USART2EN (1UL << 17)
#define USART_CR1_UE          (1UL << 0)
#define USART_CR1_TE          (1UL << 3)
#define USART_ISR_TXE         (1UL << 7)

void uart2_init(void)
{
    RCC_AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC_APB1ENR1 |= RCC_APB1ENR1_USART2EN;

    USART2_CR1 = 0UL;

    /* PA2 = USART2_TX, AF7. */
    GPIOA_MODER &= ~(3UL << (2UL * 2UL));
    GPIOA_MODER |=  (2UL << (2UL * 2UL));
    GPIOA_OTYPER &= ~(1UL << 2);
    GPIOA_OSPEEDR |= (3UL << (2UL * 2UL));
    GPIOA_PUPDR &= ~(3UL << (2UL * 2UL));
    GPIOA_AFRL &= ~(0xFUL << (2UL * 4UL));
    GPIOA_AFRL |=  (7UL << (2UL * 4UL));

    /* Default MSI/PCLK1 is 4 MHz: 4,000,000 / 115,200 ~= 35. */
    USART2_BRR = 35UL;
    USART2_CR1 = USART_CR1_TE | USART_CR1_UE;
}

void uart2_putc(char c)
{
    while ((USART2_ISR & USART_ISR_TXE) == 0UL) {
    }

    USART2_TDR = (uint32_t)(uint8_t)c;
}

/* Sends a null-terminated string character by character. */
void uart2_puts(const char *s)
{
    while (*s) uart2_putc(*s++);
}

/* Prints a byte as "0xNN" over UART. */
void uart2_print_hex(uint8_t val)
{
    const char hex[] = "0123456789ABCDEF"; /* hexadecimal character reference */
    uart2_putc('0');
    uart2_putc('x');
    uart2_putc(hex[(val >> 4) & 0xF]);  /* prints upper nibble */
    uart2_putc(hex[val & 0xF]);         /* prints lower nibble */
}
