/*
 * i2c.c — register-level I2C1 driver  (origin: Lab 3)
 *
 * Bare-metal version: the CMSIS device header (stm32l4xx.h) has been
 * replaced with raw MMIO defines, in the same style as bsp.c and uart.c,
 * so the project builds with no external include paths.
 */

#include <stdint.h>
#include "i2c.h"

/* ---- peripheral base addresses (STM32L432KC) ---- */
#define RCC_BASE       0x40021000UL
#define GPIOB_BASE     0x48000400UL
#define I2C1_BASE      0x40005400UL

/* ---- RCC clock enables ---- */
#define RCC_AHB2ENR    (*(volatile uint32_t *)(RCC_BASE + 0x4CUL))
#define RCC_APB1ENR1   (*(volatile uint32_t *)(RCC_BASE + 0x58UL))
#define GPIOBEN        (1U << 1)     /* AHB2ENR:  GPIOB clock enable */
#define I2C1EN         (1U << 21)    /* APB1ENR1: I2C1 clock enable  */

/* ---- GPIOB registers ---- */
#define GPIOB_MODER    (*(volatile uint32_t *)(GPIOB_BASE + 0x00UL))
#define GPIOB_OTYPER   (*(volatile uint32_t *)(GPIOB_BASE + 0x04UL))
#define GPIOB_AFRL     (*(volatile uint32_t *)(GPIOB_BASE + 0x20UL))  /* AFR[0] */

/* ---- I2C1 registers ---- */
#define I2C1_CR1       (*(volatile uint32_t *)(I2C1_BASE + 0x00UL))
#define I2C1_CR2       (*(volatile uint32_t *)(I2C1_BASE + 0x04UL))
#define I2C1_TIMINGR   (*(volatile uint32_t *)(I2C1_BASE + 0x10UL))
#define I2C1_ISR       (*(volatile uint32_t *)(I2C1_BASE + 0x18UL))
#define I2C1_RXDR      (*(volatile uint32_t *)(I2C1_BASE + 0x24UL))
#define I2C1_TXDR      (*(volatile uint32_t *)(I2C1_BASE + 0x28UL))

/* ---- I2C bit masks (replace the CMSIS *_Msk names) ---- */
#define I2C_CR1_PE         (1UL << 0)    /* peripheral enable            */
#define I2C_CR2_RD_WRN     (1UL << 10)   /* transfer direction: 1 = read */
#define I2C_CR2_START      (1UL << 13)   /* generate START               */
#define I2C_CR2_STOP       (1UL << 14)   /* generate STOP                */
#define I2C_CR2_AUTOEND    (1UL << 25)   /* automatic STOP after NBYTES  */
#define I2C_ISR_TXIS       (1UL << 1)    /* transmit data register empty */
#define I2C_ISR_RXNE       (1UL << 2)    /* receive data register full   */
#define I2C_ISR_TC         (1UL << 6)    /* transfer complete            */

/*
 * i2c1_init()
 * Configures PB6 (SCL) and PB7 (SDA) as AF4 Open-Drain.
 * Loads TIMINGR for 100 kHz Standard Mode at 4 MHz APB1.
 */
void i2c1_init(void) {
    /* Step 1: Enable GPIOB and I2C1 clocks */
    RCC_AHB2ENR  |= GPIOBEN;
    RCC_APB1ENR1 |= I2C1EN;

    /* Step 2: Set PB6 and PB7 to Alternate Function mode (MODER = 10) */
    GPIOB_MODER &= ~((3U << 12) | (3U << 14));   /* clear PB6/PB7 mode bits */
    GPIOB_MODER |=  ((2U << 12) | (2U << 14));

    /* Step 3: Set PB6 and PB7 as Open-Drain (needed for the shared bus) */
    GPIOB_OTYPER |= (1U << 6) | (1U << 7);

    /* Step 4: Select AF4 for PB6 (SCL) and PB7 (SDA) in AFRL */
    GPIOB_AFRL &= ~((0xFU << 24) | (0xFU << 28));
    GPIOB_AFRL |=  ((4U   << 24) | (4U   << 28));

    /* Step 5: Disable PE before writing TIMINGR */
    I2C1_CR1 &= ~I2C_CR1_PE;

    /* Step 6: 100 kHz Standard Mode at 4 MHz APB1 */
    I2C1_TIMINGR = 0x00100D14;

    /* Step 7: Enable I2C1 peripheral */
    I2C1_CR1 |= I2C_CR1_PE;
}

/*
 * i2c1_write_reg()
 * Writes a single byte to a slave register.
 * Uses AUTOEND so hardware generates STOP automatically.
 */
void i2c1_write_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t value) {
    /* NBYTES = 2 (reg_addr + value), START, AUTOEND */
    I2C1_CR2 = ((uint32_t)dev_addr << 1) |   /* SADD in bits [7:1] */
               ((uint32_t)(2U)     << 16) |  /* NBYTES = 2         */
               I2C_CR2_START             |
               I2C_CR2_AUTOEND;

    /* Send register address */
    while (!(I2C1_ISR & I2C_ISR_TXIS));
    I2C1_TXDR = reg_addr;

    /* Send value */
    while (!(I2C1_ISR & I2C_ISR_TXIS));
    I2C1_TXDR = value;

    /* Wait for STOP to clear — confirms bus is idle */
    while (I2C1_CR2 & I2C_CR2_STOP);
}

/*
 * i2c1_read()
 * Two-phase read:
 *   Phase 1 — write the register address (write direction)
 *   Phase 2 — repeated START, read 'size' bytes (read direction)
 */
void i2c1_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint32_t size) {
    /* Phase 1: write register address */
    I2C1_CR2 = ((uint32_t)dev_addr << 1) |
               ((uint32_t)(1U)     << 16) |  /* NBYTES = 1 */
               I2C_CR2_START;

    while (!(I2C1_ISR & I2C_ISR_TXIS));
    I2C1_TXDR = reg_addr;
    while (!(I2C1_ISR & I2C_ISR_TC));        /* wait for transfer complete */

    /* Phase 2: repeated START, read bytes */
    I2C1_CR2 = ((uint32_t)dev_addr << 1) |
               ((uint32_t)size     << 16) |
               I2C_CR2_RD_WRN            |
               I2C_CR2_START;

    for (uint32_t i = 0; i < size; i++) {
        while (!(I2C1_ISR & I2C_ISR_RXNE));
        data[i] = (uint8_t)I2C1_RXDR;
    }

    /* Generate STOP */
    I2C1_CR2 |= I2C_CR2_STOP;
}
