/**
 * @file    fish_smg.h
 * @brief   鱼缸24V水泵数码管显示驱动头文件
 * @note    基于TM1640数码管驱动芯片，软件模拟I2C协议通信
 *          8字节显存（data_1[0]~data_1[7]），8位数码管
 */

#ifndef SMG_H
#define SMG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 数码管I2C引脚定义（软件模拟I2C） ========== */
#define SMG_CLK_PIN             GPIO_PIN_7
#define SMG_CLK_PORT            GPIOA
#define SMG_CLK_RCC             RCC_PERIPH_CLK_GPIOA

#define SMG_DIN_PIN             GPIO_PIN_1
#define SMG_DIN_PORT            GPIOC
#define SMG_DIN_RCC             RCC_PERIPH_CLK_GPIOC

/* ========== TM1640通信参数 ========== */
#define SMG_GRID_COUNT      16
#define TIME_DEFAULT_VALUE  10
#define SMG_BRIGHTNESS      0x8b


/* ========== 函数声明 ========== */
void smg_init(void);
void smg_show(uint8_t n);
void clear_data(void);

void add_smg1_2(unsigned char  num);
void add_smg3_4(unsigned char  num);
void add_humidity(uint8_t humidity);
void add_gz(char num);
void add_ms(char num,char ok);
void add_ccb(char num);
#ifdef __cplusplus
}
#endif

#endif /* SMG_H */
