/**
 * @file    ntc.h
 * @brief   NTC 温度采样与过流保护头文件
 * @note    NTC: PB1/AN0；过流: PB3/AN5；通过 VBGR 计算实际 VDDA
 */

#ifndef NTC_H
#define NTC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"

/* ========== ADC 引脚/通道 ========== */
#define NTC_ADC_PIN             GPIO_PIN_1
#define NTC_ADC_PORT            GPIOB
#define NTC_ADC_RCC             RCC_PERIPH_CLK_GPIOB
#define NTC_ADC_CHANNEL         ADC_CHANNEL_0

#define OC_ADC_PIN              GPIO_PIN_3
#define OC_ADC_PORT             GPIOB
#define OC_ADC_RCC              RCC_PERIPH_CLK_GPIOB
#define OC_ADC_CHANNEL          ADC_CHANNEL_5

#define VREF_ADC_CHANNEL        ADC_CHANNEL_VBGR

/* ========== 保护阈值 ========== */
#define TEMP_ALARM              75      /* 高温报警 */
#define TEMP_GEAR_MAX           60
#define TEMP_GEAR_MIN           20
#define TEMP_GEAR_DEFAULT       30

#define OC_ADC_THRESHOLD        95      /* 沿用源工程过流阈值 */

/* NTC 断开/短路检测阈值（中值滤波后的原始 ADC，快速判断，不等 EMA 收敛） */
#define NTC_DISCONNECT_ADC_HIGH 3800    /* 断路：ADC 接近满量程（VDDA 上拉） */
#define NTC_DISCONNECT_ADC_LOW  50      /* 短路：ADC 接近 0 */

/* ========== 采样滤波 ========== */
#define NTC_SAMPLE_SIZE         10
#define OC_SAMPLE_SIZE          10

/* ========== 函数声明 ========== */
void ntc_init(void);
void ntc_task_100ms(void);
uint16_t ntc_get_adc_raw(void);
uint16_t oc_get_adc_raw(void);
uint8_t ntc_get_temperature(void);
uint16_t oc_get_value(void);
uint8_t ntc_is_short(void);
uint8_t ntc_is_overcurrent(void);
uint8_t ntc_is_overheat(void);

#ifdef __cplusplus
}
#endif

#endif /* NTC_H */
