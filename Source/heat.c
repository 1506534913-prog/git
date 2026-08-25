/**
 * @file    heat.c
 * @brief   加热垫驱动实现
 * @note    PB2 低电平有效加热，慢速占空比
 */

#include "heat.h"

static volatile uint8_t s_heat_pwr = 0;
static uint8_t s_pwm_cnt = 0;

void heat_init(void)
{
    s_heat_pwr = 0;
    s_pwm_cnt = 0;
    std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
}

void heat_set_power(uint8_t pwr)
{
    if (pwr > 100)
    {
        pwr = 100;
    }

    /* 仅在功率实际改变时，重新开始一个 PWM 周期 */
    if (s_heat_pwr != pwr)
    {
        s_heat_pwr = pwr;
        s_pwm_cnt = 0;
    }

    /* 关闭命令立即生效 */
    if (pwr == 0)
    {
        std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
    }
}

/* 每 10ms 调用一次：PWM 周期为 100 × 10ms = 1 秒 */
void heat_task_10ms(void)
{
    uint8_t pwr = s_heat_pwr;

    if (pwr == 0)
    {
        std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
        s_pwm_cnt = 0;
        return;
    }

    if (pwr >= 100)
    {
        std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
        s_pwm_cnt = 0;
        return;
    }

    /* 例如：
       40%：前 400ms 开，后 600ms 关
       80%：前 800ms 开，后 200ms 关 */
    if (s_pwm_cnt < pwr)
    {
        std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
    }
    else
    {
        std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
    }

    s_pwm_cnt++;

    if (s_pwm_cnt >= 100)
    {
        s_pwm_cnt = 0;
    }
}
