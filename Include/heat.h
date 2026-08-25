/**
 * @file    heat.h
 * @brief   加热垫驱动头文件
 * @note    PB2 低电平有效加热，采用慢速占空比控制
 */

#ifndef HEAT_H
#define HEAT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 加热垫引脚 ========== */
#define HEAT_PIN                GPIO_PIN_0
#define HEAT_PORT               GPIOA
#define HEAT_RCC                RCC_PERIPH_CLK_GPIOA

/* ========== 加热功率档位 ========== */
typedef enum {
    HEAT_PWR_OFF = 0,
    HEAT_PWR_LOW = 40,
    HEAT_PWR_MID = 80,
    HEAT_PWR_MAX = 100
} HeatPwr_t;

/* ========== 函数声明 ========== */
void heat_init(void);
void heat_set_power(uint8_t pwr);
void heat_task_10ms(void);

#ifdef __cplusplus
}
#endif

#endif /* HEAT_H */
