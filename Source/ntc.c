/**
 * @file    ntc.c
 * @brief   NTC temperature sampling
 * @note    New hardware removes ADC_INA_HOT/OC_ADC overcurrent sampling
 */

#include "ntc.h"
#include "app.h"

/* 100-point temperature lookup table (proportional ADC, VDD=5V) */
#define TEMP_LIST_SIZE  100
static const uint16_t Temp_List[TEMP_LIST_SIZE] = {
    3594,3594-33*1,3594-33*2,3594-33*3,3594-33*4,3594-33*5,3594-33*6,3594-33*7,3594-33*8,3594-33*9,
    3259,3259-35*1,3259-35*2,3259-35*3,3259-35*4,3259-35*5,3259-35*6,3259-35*7,3259-35*8,3259-35*9,
    2907,2907-40*1,2907-40*2,2907-40*3,2907-40*4,2907-40*5,2907-40*6,2907-40*7,2907-40*8,2907-40*9,
    2507,2507-41*1,2507-41*2,2507-41*3,2507-41*4,2507-41*5,2507-41*6,2507-41*7,2507-41*8,2507-41*9,
    2091,2091-39*1,2091-39*2,2091-39*3,2091-39*4,2091-39*5,2091-39*6,2091-39*7,2091-39*8,2091-39*9,
    1695,1695-39*1,1695-39*2,1695-39*3,1695-39*4,1695-39*5,1695-39*6,1695-39*7,1695-39*8,1695-39*9,
    1328,1328-36*1,1328-36*2,1328-36*3,1328-36*4,1328-36*5,1328-36*6,1328-36*7,1328-36*8,1328-36*9,
    1046,1046-28*1,1046-28*2,1046-28*3,1046-28*4,1046-28*5,1046-28*6,1046-28*7,1046-28*8,1046-28*9,
    809,809-21*1,809-21*2,809-21*3,809-21*4,809-21*5,809-21*6,809-21*7,809-21*8,809-21*9,
    809-21*10,809-21*11,809-21*12,809-21*13,809-21*14,809-21*15,809-21*16,809-21*17,809-21*18,809-21*19
};

static uint16_t s_ntc_raw = 0;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
static uint16_t s_oc_raw = 0;
#endif
static uint16_t s_ntc_ema = 0;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
static uint16_t s_oc_ema = 0;
#endif
static uint8_t  s_ema_init = 0;
static uint8_t  s_temp_real = 30;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
static uint16_t s_oc_value = 0;
#endif

static uint16_t s_ntc_buf[NTC_SAMPLE_SIZE];
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
static uint16_t s_oc_buf[OC_SAMPLE_SIZE];
#endif
static uint8_t  s_ntc_idx = 0;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
static uint8_t  s_oc_idx = 0;
#endif

void ntc_init(void)
{
    std_gpio_init_t gpio_config = {0};

    std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_ADC);
    std_rcc_gpio_clk_enable(NTC_ADC_RCC);

    gpio_config.mode = GPIO_MODE_ANALOG;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;

    gpio_config.pin = NTC_ADC_PIN;
    std_gpio_init(NTC_ADC_PORT, &gpio_config);

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC，PA6 不再配置为模拟输入 */
    gpio_config.pin = OC_ADC_PIN;
    std_gpio_init(OC_ADC_PORT, &gpio_config);
#endif

    std_adc_clock_config(ADC_CK_DIV16);
    std_adc_conversion_mode_config(ADC_SINGLE_CONVER_MODE);
    std_adc_trig_sw();
    std_adc_sampt_time_config(ADC_SAMPTIME_239CYCLES);
    std_adc_scan_direction_config(ADC_SCAN_DIR_FORWARD);
    std_adc_wait_mode_enable();
    std_adc_mode_config(ADC_MODE_NORMAL);

    std_adc_enable();
    std_delayus(ADC_EN_DELAY);

    std_adc_calibration_enable();
    while(std_adc_get_flag(ADC_FLAG_EOCAL) == 0U);
    std_adc_clear_flag(ADC_FLAG_EOCAL);

    s_ntc_idx = 0;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_idx = 0;
#endif
    s_ema_init = 0;
}

static uint16_t ntc_adc_sample(uint32_t channel)
{
    uint16_t val;

    std_adc_fix_sequence_channel_disable(ADC_CHANNEL_ALL);
    std_adc_fix_sequence_channel_enable(channel);

    std_adc_start_conversion();
    while(!std_adc_get_flag(ADC_FLAG_EOC));
    val = std_adc_get_conversion_value();
    std_adc_clear_flag(ADC_FLAG_EOC);

    return val;
}

static uint16_t ntc_median_filter(uint16_t *buf, uint8_t size)
{
    uint8_t i, j;
    uint16_t tmp;
    uint16_t sorted[16];

    for (i = 0; i < size; i++)
        sorted[i] = buf[i];

    for (i = 0; i < size - 1; i++)
    {
        for (j = 0; j < size - 1 - i; j++)
        {
            if (sorted[j] > sorted[j + 1])
            {
                tmp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = tmp;
            }
        }
    }

    if (size % 2 == 0)
        return (sorted[size / 2 - 1] + sorted[size / 2]) / 2;
    else
        return sorted[size / 2];
}

static uint8_t ntc_adc_to_temp(uint16_t adc_value)
{
    uint8_t i;

    for (i = 0; i < TEMP_LIST_SIZE; i++)
    {
        if (adc_value >= Temp_List[i])
            return i;
    }

    return 0;
}

void ntc_task_100ms(void)
{
    /* collect one sample per 100ms into batch buffer */
    s_ntc_buf[s_ntc_idx] = ntc_adc_sample(NTC_ADC_CHANNEL);
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_buf[s_oc_idx]  = ntc_adc_sample(OC_ADC_CHANNEL);
#endif

    s_ntc_idx++;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_idx++;
#endif

    /* wait until 10 samples collected (1s) */
    if (s_ntc_idx < NTC_SAMPLE_SIZE)
        return;

    /* batch complete, reset index for next batch */
    s_ntc_idx = 0;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_idx  = 0;
#endif

    /* median filter */
    s_ntc_raw = ntc_median_filter(s_ntc_buf, NTC_SAMPLE_SIZE);
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_raw  = ntc_median_filter(s_oc_buf, OC_SAMPLE_SIZE);
#endif

    /* NTC reconnected detection: raw value back to normal range while EMA is still high → reset EMA */
    if (s_ema_init &&
        s_ntc_raw < NTC_DISCONNECT_ADC_HIGH &&
        s_ntc_ema >= NTC_DISCONNECT_ADC_HIGH)
    {
        s_ema_init = 0;
    }

    /* EMA smoothing, alpha = 1/8 (~8s time constant) */
    if (!s_ema_init)
    {
        s_ntc_ema = s_ntc_raw;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
        s_oc_ema  = s_oc_raw;
#endif
        s_ema_init = 1;
    }
    else
    {
        s_ntc_ema = (s_ntc_ema * 7 + s_ntc_raw * 1) / 8;
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
        s_oc_ema  = (s_oc_ema * 7 + s_oc_raw * 1) / 8;
#endif
    }

    /* proportional measurement: EMA-smoothed value -> table lookup */
    s_temp_real = ntc_adc_to_temp(s_ntc_ema);
#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
    s_oc_value  = s_oc_ema;
#endif
}

uint16_t ntc_get_adc_raw(void)
{
    return s_ntc_raw;
}

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
uint16_t oc_get_adc_raw(void)
{
    return s_oc_raw;
}
#endif

uint8_t ntc_get_temperature(void)
{
    return s_temp_real;
}

/* NTC经过中值滤波、EMA和平滑查表后的最终整数温度。 */
uint8_t ntc_get_final_temperature(void)
{
    return s_temp_real;
}

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
uint16_t oc_get_value(void)
{
    return s_oc_value;
}
#endif

uint8_t ntc_is_short(void)
{
    /* short (ADC~0) or disconnect (ADC~VDD): fast detection via median-filtered raw ADC */
    return (s_ntc_raw >= NTC_DISCONNECT_ADC_HIGH) ||
           (s_ntc_raw <= NTC_DISCONNECT_ADC_LOW);
}

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC */
uint8_t ntc_is_overcurrent(void)
{
    return (s_oc_value >= OC_ADC_THRESHOLD);
}
#endif

uint8_t ntc_is_overheat(void)
{
    return (s_temp_real >= TEMP_ALARM);
}
