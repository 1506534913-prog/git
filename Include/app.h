/**
 * @file    app.h
 * @brief   SC09 应用层头文件
 * @note    状态机、按键动作、显示刷新、掉电记忆
 */

#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"
#include "key.h"
#include "ccb.h"
#include "gz.h"

/* ========== 时间档位 ========== */
#define TIME_GEAR_MAX           12
#define TIME_GEAR_MIN           1
#define TIME_GEAR_DEFAULT       8

/* ========== 显示符号 ========== */
#define DISP_ERR_OC             201     /* E2 过流 */
#define DISP_ERR_NTC            203     /* E3 NTC 故障 */
#define DISP_ERR_HOT            205     /* EH 高温 */

/* ========== 错误码 ========== */
typedef enum {
    ERR_NONE = 0,
    ERR_OC = 2,         /* 过流 */
    ERR_NTC = 3,        /* NTC 断路/短路 */
    ERR_HOT = 5         /* 超温 */
} ErrorCode_t;

/* ========== 应用全局变量 ========== */
extern uint8_t g_on_off;
extern uint8_t g_temp_set;
extern uint8_t g_time_set;
extern uint8_t g_time_remain;
extern uint8_t g_temp_real;
extern CcbMode_t g_ccb_mode;
extern GzMode_t g_gz_mode;
extern ErrorCode_t g_error;
extern uint8_t g_led_key_on;

/* ========== 函数声明 ========== */
void app_init(void);
void app_power_on(void);
void app_power_off(void);
void app_key_action(KeyID_t key);
void app_task_10ms(void);
void app_task_100ms(void);
void app_display_update(void);
void app_param_save(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_H */
