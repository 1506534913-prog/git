/**
 * @file    fish_pwm.h
 * @brief   鱼缸24V水泵PWM驱动头文件
 * @note    基于CIU32F003的TIM3_CH3硬件PWM输出，驱动水泵，占空比0~100%可调，分10档
 */

#ifndef TIM3_H
#define TIM3_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== PWM输出引脚定义 ========== */
/* PA3: TIM3_CH3 PWM输出（AF3复用功能），驱动水泵 */
#define PWM_OUT_PIN             GPIO_PIN_3
#define PWM_OUT_PORT            GPIOA
#define PWM_OUT_RCC             RCC_PERIPH_CLK_GPIOA

/* PA4: PWM运行指示LED（GPIO推挽输出） */
#define PWM_LED_PIN             GPIO_PIN_4
#define PWM_LED_PORT            GPIOA
#define PWM_LED_RCC             RCC_PERIPH_CLK_GPIOA

/* ========== PWM定时器参数（TIM3） ========== */
/* PSC=22固定, ARR配合实际频率缩放到4kHz: 402 × 1.87 / 4.0 ? 1 ≈ 187 */
#define PWM_TIM_PSC             (22)
#define PWM_TIM_ARR             (187)

/* ========== PWM档位占空比映射表 ========== */
#define GEAR1_PWM_VAL       40
#define GEAR2_PWM_VAL       47
#define GEAR3_PWM_VAL       50
#define GEAR4_PWM_VAL       55
#define GEAR5_PWM_VAL       60
#define GEAR6_PWM_VAL       65
#define GEAR7_PWM_VAL       70
#define GEAR8_PWM_VAL       75
#define GEAR9_PWM_VAL       80
#define GEAR10_PWM_VAL      100

/* ========== 全局变量声明 ========== */
extern uint8_t stop_flg;

/* ========== 函数声明 ========== */
void pwm_init(void);
void pwm_set_gear(uint8_t gear);
void pwm_start(uint8_t duty);
void pwm_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* TIM3_H */
