/**
 * @file    main.h
 * @brief   SC09 温控器主程序头文件
 * @note    基于华大半导体 CIU32F003 (Cortex-M0+, 48MHz)
 *          功能：NTC 温控、加热垫慢 PWM、超长波 7.83/12Hz、光子、按键、数码管显示
 */

#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"
#include "key.h"
#include "smg.h"
#include "beep.h"
#include "heat.h"
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
#include "ccb.h"
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
#include "gz.h"
#endif
#include "ntc.h"
#include "aht20.h"
#include "app.h"
#include "flash.h"

/* ========== 系统时基参数 ========== */
/* TIM1 时钟 48MHz，PSC=47，ARR=332 -> 3003Hz 蜂鸣器 ≈2.9kHz */
/* MS_DIV=3 -> 3 分频 = 1.001ms 系统时基（误差 0.1%） */
#define TIM1_PSC_VALUE          (47U)
#define TIM1_ARR_VALUE          (332U)
#define TIM1_MS_DIV             (3U)    /* 3 个 UIE 周期 = 1ms */

/* ========== 全局标志 ========== */
extern volatile uint8_t g_tick_1ms_flag;
extern volatile uint8_t g_tick_10ms_flag;
extern volatile uint8_t g_tick_100ms_flag;
extern volatile uint32_t g_sys_tick_ms;

/* ========== 函数声明 ========== */
void system_clock_config(void);
void gpio_init(void);
void tim1_init(void);
void nvic_init(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
