/**
 * @file    key.h
 * @brief   SC09 按键扫描头文件
 * @note    4 个 IO 扫描独立键与组合键
 *          两阶段扫描：阶段1全输入检测独立键，阶段2输出低电平检测组合键
 *          低电平有效，10ms 周期由 app_task_10ms() 调用
 */

#ifndef KEY_H
#define KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== 按键引脚定义（低电平有效，内部上拉） ========== */
#define KEY_TEMP_PLUS_PIN       GPIO_PIN_4   //KEY1
#define KEY_TEMP_PLUS_PORT      GPIOA
#define KEY_TEMP_PLUS_RCC       RCC_PERIPH_CLK_GPIOA

#define KEY_TIME_PLUS_PIN       GPIO_PIN_2   //KEY4
#define KEY_TIME_PLUS_PORT      GPIOB
#define KEY_TIME_PLUS_RCC       RCC_PERIPH_CLK_GPIOB

#define KEY_GZ_PIN              GPIO_PIN_3   //KEY2
#define KEY_GZ_PORT             GPIOA
#define KEY_GZ_RCC              RCC_PERIPH_CLK_GPIOA

#define KEY_COMBO_PIN           GPIO_PIN_1   //KEY3
#define KEY_COMBO_PORT          GPIOA
#define KEY_COMBO_RCC           RCC_PERIPH_CLK_GPIOA

/* ========== 按键 ID 枚举 ========== */
typedef enum {
    KEY_NONE = 0,
    KEY_POWER,          /* 开关：KEY3 + KEY4（PA1 + PB2） */
    KEY_TEMP_MINUS,     /* 温度减：KEY3 + KEY1（PA1 + PA4） */
    KEY_CCB,            /* 已停用：KEY3 + KEY2（PA1 + PA3） */
    KEY_TIME_MINUS,     /* 时间减：KEY4 + KEY2（PB2 + PA3） */
    KEY_TEMP_PLUS,      /* 温度加：KEY1（PA4） */
    KEY_TIME_PLUS,      /* 时间加：KEY4（PB2） */
    KEY_GZ,             /* 已停用：KEY2（PA3） */
    KEY_HUMIDITY        /* 湿度显示切换：KEY3（PA1） */
} KeyID_t;

/* ========== 按键状态机状态枚举 ========== */
typedef enum {
    KEY_STATE_IDLE,
    KEY_STATE_PRESS_DEBOUNCE,
    KEY_STATE_PRESSED,
    KEY_STATE_LONG_PRESS_TRIG,
    KEY_STATE_RELEASE_DEBOUNCE
} KeyState_t;

/* ========== 按键状态机参数（10ms 扫描一次） ========== */
#define DEBOUNCE_TIME       5   /* 50ms 消抖，给组合键形成留出时间 */
#define LONG_PRESS_TIME     20 /* 200ms 长按 */
#define POWER_LONG_TIME     100 /* 1s 电源长按 */

/* ========== 函数声明 ========== */
void key_init(void);
KeyID_t key_scan(void);
uint8_t key_is_pressed(void);

/* 调试变量：当前检出的原始按键 ID（调试用） */
extern volatile uint8_t g_key_raw_bitmap;

#ifdef __cplusplus
}
#endif

#endif /* KEY_H */
