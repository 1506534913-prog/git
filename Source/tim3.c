/**
 * @file    fish_pwm.c
 * @brief   鱼缸24V水泵PWM驱动实现
 * @note    基于CIU32F003的TIM3_CH3硬件PWM输出（PA3, AF3复用）
 *          PSC=47, ARR=199 → 48MHz / 48 / 200 = 5kHz
 */

#include "tim3.h"

/* ========== 全局变量 ========== */
uint8_t stop_flg = 0;

void pwm_init(void)
{
    std_gpio_init_t gpio_config = {0};
    std_tim_basic_init_t basic_init = {0};
    std_tim_output_compare_init_t oc_config = {0};

    /* GPIO时钟 */
    std_rcc_gpio_clk_enable(PWM_OUT_RCC | PWM_LED_RCC);

    /* PA3: TIM3_CH3 复用功能 */
    gpio_config.pin = PWM_OUT_PIN;
    gpio_config.mode = GPIO_MODE_ALTERNATE;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = GPIO_AF3_TIM3;
    std_gpio_init(PWM_OUT_PORT, &gpio_config);

    /* PA4: PWM指示LED，推挽输出，初始低电平 */
    gpio_config.pin = PWM_LED_PIN;
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    std_gpio_init(PWM_LED_PORT, &gpio_config);
    std_gpio_reset_pin(PWM_LED_PORT, PWM_LED_PIN);

    /* TIM3初始化（参考蜂鸣器已验证的配置流程） */
    std_rcc_apb1_clk_enable(RCC_PERIPH_CLK_TIM3);
    std_tim_work_mode1_enable(TIM3);

    basic_init.prescaler = PWM_TIM_PSC;
    basic_init.period = PWM_TIM_ARR;
    basic_init.clock_div = TIM_CLOCK_DTS_DIV1;
    std_tim_init(TIM3, &basic_init);

    oc_config.output_compare_mode = TIM_OUTPUT_MODE_PWM1;
    oc_config.output_pol = TIM_OUTPUT_POL_HIGH;
    oc_config.pulse = 0;
    oc_config.output_state = TIM_OUTPUT_ENABLE;
    std_tim_output_compare_init(TIM3, &oc_config, TIM_CHANNEL_3);
}

void pwm_set_gear(uint8_t gear)
{
    uint8_t duty;

    switch(gear)
    {
        case 1:  duty = GEAR1_PWM_VAL;  break;
        case 2:  duty = GEAR2_PWM_VAL;  break;
        case 3:  duty = GEAR3_PWM_VAL;  break;
        case 4:  duty = GEAR4_PWM_VAL;  break;
        case 5:  duty = GEAR5_PWM_VAL;  break;
        case 6:  duty = GEAR6_PWM_VAL;  break;
        case 7:  duty = GEAR7_PWM_VAL;  break;
        case 8:  duty = GEAR8_PWM_VAL;  break;
        case 9:  duty = GEAR9_PWM_VAL;  break;
        case 10: duty = GEAR10_PWM_VAL; break;
        default: duty = GEAR1_PWM_VAL;  break;
    }

    pwm_start(duty);
}

void pwm_start(uint8_t duty)
{
    uint32_t pulse;
    uint8_t inv_duty = 100 - duty;

    if(inv_duty >= 100)
        pulse = PWM_TIM_ARR + 1;
    else
        pulse = (uint32_t)inv_duty * (PWM_TIM_ARR + 1) / 100;

    std_tim_set_ccx_value(TIM3, TIM_CHANNEL_3, pulse);
    std_tim_enable(TIM3);
    std_gpio_set_pin(PWM_LED_PORT, PWM_LED_PIN);
}

void pwm_stop(void)
{
    std_tim_set_ccx_value(TIM3, TIM_CHANNEL_3, 0);
    std_tim_disable(TIM3);
    std_gpio_reset_pin(PWM_LED_PORT, PWM_LED_PIN);
}
