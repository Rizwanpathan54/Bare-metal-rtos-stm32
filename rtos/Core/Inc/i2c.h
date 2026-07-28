#ifndef I2C_H_
#define I2C_H_

#include <stdint.h>

/*
 * i2c.h — register-level I2C1 driver  (origin: Lab 3)
 *
 * Lab 3 deliverable: a register-level peripheral transaction.
 * PB6 = I2C1_SCL, PB7 = I2C1_SDA, AF4, open-drain, 100 kHz
 * Standard Mode at 4 MHz APB1.
 *
 * Verified against an MPU6050: WHO_AM_I (0x75) returns 0x68.
 *
 * The Lab 8 task set does not use I2C, so nothing in the kernel
 * calls these. The driver is kept here so the merged project does
 * not lose Lab 3 functionality; call it from main() if an IMU is
 * attached. Note that it holds the CPU in polling loops, so it must
 * not be called from a task whose execution time is being measured.
 */

/* MPU6050 register map (Lab 3) */
#define MPU6050_ADDR         0x68   /* I2C address of MPU6050            */
#define MPU6050_WHO_AM_I     0x75   /* identity register, reads 0x68     */
#define MPU6050_PWR_MGMT_1   0x6B   /* power management, clears SLEEP    */
#define MPU6050_ACCEL_XOUT_H 0x3B   /* accelerometer X high byte         */

void i2c1_init(void);
void i2c1_write_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t value);
void i2c1_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint32_t size);

#endif /* I2C_H_ */
