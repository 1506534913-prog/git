/**
 * @file    ntc.c
 * @brief   NTC 温度采样与过流保护实现
 * @note    NTC: PB1/AN0；过流: PB3/AN5；通过 VBGR 计算实际 VDDA
 */

#include "ntc.h"
#include "app.h"

/* 源工程 100 点温度查表（基于 2V ADC 参考） */
#define TEMP_LIST_SIZE  100
//static const uint16_t Temp_List[TEMP_LIST_SIZE] = {
//    4033, 4029, 4026, 4022, 4019, 4015, 4011, 4007, 4002, 3998,
//    3993, 3988, 3983, 3978, 3973, 3967, 3961, 3955, 3949, 3942,
//    3935, 3928, 3921, 3913, 3905, 3897, 3889, 3880, 3871, 3862,
//    3852, 3842, 3832, 3821, 3810, 3799, 3788, 3776, 3763, 3751,
//    3738, 3724, 3711, 3697, 3682, 3667, 3652, 3636, 3620, 3604,
//    3586, 3570, 3553, 3535, 3516, 3498, 3478, 3459, 3439, 3419,
//    3398, 3377, 3356, 3334, 3312, 3290, 3267, 3244, 3220, 3197,
//    3173, 3148, 3123, 3098, 3073, 3048, 3022, 2996, 2969, 2943,
//    2916, 2889, 2862, 2835, 2807, 2779, 2752, 2724, 2695, 2667,
//    2639, 2611, 2582, 2554, 2525, 2497, 2468, 2439, 2411, 2382
//};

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
static uint16_t s_oc_raw = 0;
static uint16_t s_vdda_mv = 5000;
static uint8_t  s_temp_real = 0;
static uint16_t s_oc_value = 0;

static uint16_t s_ntc_buf[NTC_SAMPLE_SIZE];
static uint16_t s_oc_buf[OC_SAMPLE_SIZE];
static uint8_t  s_ntc_idx = 0;
static uint8_t  s_oc_idx = 0;
static uint8_t  s_buf_init = 0;

void ntc_init(void)
{
    std_gpio_init_t gpio_config = {0};

    /* 使能 ADC 和 GPIO 时钟 */
    std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_ADC);
    std_rcc_gpio_clk_enable(NTC_ADC_RCC | OC_ADC_RCC);

    /* PB1/PB3 模拟输入 */
    gpio_config.mode = GPIO_MODE_ANALOG;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;

    gpio_config.pin = NTC_ADC_PIN;
    std_gpio_init(NTC_ADC_PORT, &gpio_config);

    gpio_config.pin = OC_ADC_PIN;
    std_gpio_init(OC_ADC_PORT, &gpio_config);

    /* ADC 配置 */
    std_adc_clock_config(ADC_CK_DIV16);
    std_adc_conversion_mode_config(ADC_SINGLE_CONVER_MODE);
    std_adc_trig_sw();
    std_adc_sampt_time_config(ADC_SAMPTIME_239CYCLES);
    std_adc_scan_direction_config(ADC_SCAN_DIR_FORWARD);
    std_adc_wait_mode_enable();
    std_adc_mode_config(ADC_MODE_NORMAL);

    /* 使能内部 VBGR 通道，等待稳定 */
    std_adc_internal_channel_vbgr_enable();
    std_delayus(ADC_VBGR_CHANNEL_DELAY);

    /* 使能 ADC */
    std_adc_enable();
    std_delayus(ADC_EN_DELAY);

    /* ADC 校准 */
    std_adc_calibration_enable();
    while(std_adc_get_flag(ADC_FLAG_EOCAL) == 0U);
    std_adc_clear_flag(ADC_FLAG_EOCAL);

    s_ntc_idx = 0;
    s_oc_idx = 0;
    s_buf_init = 0;
}

/* 单通道软件触发采样 */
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

/* 冒泡排序后取中值 */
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

/* 将当前 VDDA 参考下的 ADC 值缩放到源工程 2V 参考 */
static uint16_t ntc_scale_to_2v(uint16_t raw)
{
    uint32_t scaled;

    if (s_vdda_mv == 0)
        return raw;

    scaled = (uint32_t)raw * s_vdda_mv / 2000;
    if (scaled > 4095)
        scaled = 4095;

    return (uint16_t)scaled;
}

/* ADC 值转温度 */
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
    uint16_t vbgr;
    uint16_t ntc_scaled;
    uint16_t oc_scaled;
    uint8_t i;

    /* 先采 VBGR 计算 VDDA */
    vbgr = ntc_adc_sample(VREF_ADC_CHANNEL);
    if (vbgr > 0)
        s_vdda_mv = (uint16_t)std_adc_calc_vref_voltage(vbgr);

    /* 采样 NTC 和过流 */
    s_ntc_buf[s_ntc_idx] = ntc_adc_sample(NTC_ADC_CHANNEL);
    s_oc_buf[s_oc_idx] = ntc_adc_sample(OC_ADC_CHANNEL);

    s_ntc_idx++;
    s_oc_idx++;

    if (s_ntc_idx >= NTC_SAMPLE_SIZE) s_ntc_idx = 0;
    if (s_oc_idx >= OC_SAMPLE_SIZE) s_oc_idx = 0;

    if (!s_buf_init)
    {
        if (s_ntc_idx == 0 && s_oc_idx == 0)
        {
            s_buf_init = 1;
            for (i = 1; i < NTC_SAMPLE_SIZE; i++)
                s_ntc_buf[i] = s_ntc_buf[0];
            for (i = 1; i < OC_SAMPLE_SIZE; i++)
                s_oc_buf[i] = s_oc_buf[0];
        }
        return;
    }

    /* 中值滤波 */
    s_ntc_raw = ntc_median_filter(s_ntc_buf, NTC_SAMPLE_SIZE);
    s_oc_raw = ntc_median_filter(s_oc_buf, OC_SAMPLE_SIZE);

    /* 缩放到 2V 参考 */
    ntc_scaled = ntc_scale_to_2v(s_ntc_raw);
    oc_scaled = ntc_scale_to_2v(s_oc_raw);

    s_temp_real = ntc_adc_to_temp(ntc_scaled);
    s_oc_value = oc_scaled;
}

uint16_t ntc_get_adc_raw(void)
{
    return s_ntc_raw;
}

uint16_t oc_get_adc_raw(void)
{
    return s_oc_raw;
}

uint8_t ntc_get_temperature(void)
{
    return s_temp_real;
}

uint16_t oc_get_value(void)
{
    return s_oc_value;
}

uint8_t ntc_is_short(void)
{
    /* 短路（ADC≈0）、断路（ADC≈满量程）：通过中值滤波后的原始 ADC 快速判断，
       不再等待 EMA 收敛到 ≤1°C，拔掉 NTC 立即判定 */
    return (s_ntc_raw >= NTC_DISCONNECT_ADC_HIGH) ||
           (s_ntc_raw <= NTC_DISCONNECT_ADC_LOW) ||
           (s_temp_real <= 1);
}

uint8_t ntc_is_overcurrent(void)
{
    return (s_oc_value >= OC_ADC_THRESHOLD);
}

uint8_t ntc_is_overheat(void)
{
    return (s_temp_real >= TEMP_ALARM);
}
