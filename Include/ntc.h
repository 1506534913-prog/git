/**
 * @file    ntc.h
 * @brief   NTC 温度采样头文件
 * @note    新版硬件已取消 ADC_INA_HOT/OC_ADC 过流采样
 */

#ifndef NTC_H
#define NTC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== ADC 引脚/通道 ========== */
#define NTC_ADC_PIN             GPIO_PIN_0
#define NTC_ADC_PORT            GPIOB
#define NTC_ADC_RCC             RCC_PERIPH_CLK_GPIOB
#define NTC_ADC_CHANNEL         ADC_CHANNEL_7

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC，PA6 保持未使用 */
#define OC_ADC_PIN              GPIO_PIN_6
#define OC_ADC_PORT             GPIOA
#define OC_ADC_RCC              RCC_PERIPH_CLK_GPIOA
#define OC_ADC_CHANNEL          ADC_CHANNEL_3
#endif

/* ========== 保护阈值 ========== */
#define TEMP_ALARM              75      /* 高温报警 */
#define TEMP_GEAR_MAX           60
#define TEMP_GEAR_MIN           20
#define TEMP_GEAR_DEFAULT       30

#if 0  /* 新版硬件已取消过流采样 */
#define OC_ADC_THRESHOLD        58     /* 过流阈值（原始 ADC 比例式） */
#endif

/* NTC 断开/短路检测阈值（中值滤波后的原始 ADC，快速判断，不等 EMA 收敛） */
#define NTC_DISCONNECT_ADC_HIGH 3800    /* 断路：ADC 接近满量程（VDDA 上拉） */
#define NTC_DISCONNECT_ADC_LOW  50      /* 短路：ADC 接近 0 */

/* ========== 采样滤波 ========== */
#define NTC_SAMPLE_SIZE         10
#if 0  /* 新版硬件已取消过流采样 */
#define OC_SAMPLE_SIZE          10
#endif

/* ========== 函数声明 ========== */
void ntc_init(void);
void ntc_task_100ms(void);
uint16_t ntc_get_adc_raw(void);
#if 0  /* 新版硬件已取消过流采样 */
uint16_t oc_get_adc_raw(void);
#endif
uint8_t ntc_get_temperature(void);
uint8_t ntc_get_final_temperature(void);
#if 0  /* 新版硬件已取消过流采样 */
uint16_t oc_get_value(void);
#endif
uint8_t ntc_is_short(void);
#if 0  /* 新版硬件已取消过流采样 */
uint8_t ntc_is_overcurrent(void);
#endif
uint8_t ntc_is_overheat(void);

#ifdef __cplusplus
}
#endif

#endif /* NTC_H */
