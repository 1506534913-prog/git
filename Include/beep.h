/**
 * @file    beep.h
 * @brief   蜂鸣器驱动头文件
 * @note    PB7(TIM1_CH4) 输出 4kHz PWM，高电平有效，不响时拉低
 */

#ifndef BEEP_H
#define BEEP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 蜂鸣器引脚 ========== */
#define BEEP_PIN                GPIO_PIN_7
#define BEEP_PORT               GPIOB
#define BEEP_RCC                RCC_PERIPH_CLK_GPIOB
#define BEEP_TIM_AF             GPIO_AF4_TIM1   /* PB7 -> TIM1_CH4 */

/* ========== 蜂鸣器参数 ========== */
#define BEEP_FREQ_HZ            2900
#define BEEP_TIM_PSC            47
#define BEEP_TIM_ARR            332     /* 48MHz / 48 / 333 ≈ 3003Hz（≈2.9kHz） */
#define BEEP_DUTY               166     /* 50% 占空比 */

/* 开机鸣叫时长 100ms，由 app 层调用 */
#define BEEP_STARTUP_MS         100

/* ========== 函数声明 ========== */
void beep_init(void);
void beep_on(void);
void beep_off(void);
void beep_set(uint16_t ms);
void beep_task_1ms(void);

#ifdef __cplusplus
}
#endif

#endif /* BEEP_H */
