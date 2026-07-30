/**
 * @file    ccb.h
 * @brief   超长波驱动头文件
 * @note    PB5 / PA4 输出 7.83Hz / 12Hz 交替波形
 */

#ifndef CCB_H
#define CCB_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 超长波引脚 ========== */
#define CCB_PIN1                GPIO_PIN_5
#define CCB_PORT1               GPIOB
#define CCB_RCC1                RCC_PERIPH_CLK_GPIOB

#define CCB_PIN2                GPIO_PIN_4
#define CCB_PORT2               GPIOA
#define CCB_RCC2                RCC_PERIPH_CLK_GPIOA

/* ========== 模式 ========== */
typedef enum {
    CCB_MODE_OFF = 0,
    CCB_MODE_7_8HZ,
    CCB_MODE_12HZ
} CcbMode_t;

/* ========== 函数声明 ========== */
void ccb_init(void);
void ccb_set_mode(CcbMode_t mode);
void ccb_task_1ms(void);

#ifdef __cplusplus
}
#endif

#endif /* CCB_H */
