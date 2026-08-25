/**
 * @file    aht20.h
 * @brief   AHT20 温湿度传感器头文�?
 * @note    
 */

#ifndef AHT20_H
#define AHT20_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 温湿度传感器I2C引脚定义（软件模拟I2C�?========== */
#define AHT20_CLK_PIN             GPIO_PIN_3
#define AHT20_CLK_PORT            GPIOB
#define AHT20_CLK_RCC             RCC_PERIPH_CLK_GPIOB

#define AHT20_DIN_PIN             GPIO_PIN_4
#define AHT20_DIN_PORT            GPIOB
#define AHT20_DIN_RCC             RCC_PERIPH_CLK_GPIOB

#define AHT20_I2C_WRITE_ADDR      0x70
#define AHT20_I2C_READ_ADDR       0x71

void aht20_init(void);
uint8_t aht20_i2c_write(const uint8_t *data, uint8_t length);
uint8_t aht20_i2c_read(uint8_t *data, uint8_t length);
uint8_t Calc_CRC8(const uint8_t *message, uint8_t num);
uint8_t aht20_start_measurement(void);
uint8_t aht20_read_measurement(void);
uint8_t aht20_read_procedure(void);
int16_t aht20_get_temperature_x10(void);
uint16_t aht20_get_humidity_x10(void);
uint8_t aht20_filter_is_ready(void);
#ifdef __cplusplus
}
#endif

#endif /* AHT20_H */
