/**
 * @file    gz.h
 * @brief   光子驱动头文件
 * @note    PA6 开机常亮，PA5 受光子键控制 7.83Hz 闪烁
 */

#ifndef GZ_H
#define GZ_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 光子引脚 ========== */
#define GZ_AM1_PIN              GPIO_PIN_6
#define GZ_AM1_PORT             GPIOA
#define GZ_AM1_RCC              RCC_PERIPH_CLK_GPIOA

#define GZ_AM2_PIN              GPIO_PIN_5
#define GZ_AM2_PORT             GPIOA
#define GZ_AM2_RCC              RCC_PERIPH_CLK_GPIOA

/* ========== 模式 ========== */
typedef enum {
    GZ_MODE_OFF = 0,
    GZ_MODE_7_8HZ,
    GZ_MODE_ON
} GzMode_t;

/* ========== 函数声明 ========== */
void gz_init(void);
void gz_set_mode(GzMode_t mode);
void gz_task_1ms(void);

#ifdef __cplusplus
}
#endif

#endif /* GZ_H */
