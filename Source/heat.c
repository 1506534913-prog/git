/**
 * @file    heat.c
 * @brief   加热垫驱动实现
 * @note    PB2 低电平有效加热，慢速占空比
 */

#include "heat.h"

static uint8_t s_heat_pwr = 0;
static uint8_t s_pwm_cnt = 0;

void heat_init(void)
{
    s_heat_pwr = 0;
    s_pwm_cnt = 0;
    std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
}

void heat_set_power(uint8_t pwr)
{
    if (pwr > 100)
        pwr = 100;
    s_heat_pwr = pwr;
    s_pwm_cnt = 0;

    if (pwr == 0)
    {
        std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
    }
}

void heat_task_1ms(void)
{
    if (s_heat_pwr == 0)
    {
        std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
        return;
    }

    if (s_heat_pwr >= 100)
    {
        std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
        return;
    }

    /* 周期 90ms，与源工程一致 */
    if (++s_pwm_cnt > 90)
        s_pwm_cnt = 1;

    if (s_heat_pwr == 40)
    {
        /* 30ms 加热 / 60ms 停止 */
        if (s_pwm_cnt <= 30)
            std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
        else
            std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
    }
    else if (s_heat_pwr == 80)
    {
        /* 72ms 加热 / 18ms 停止 */
        if (s_pwm_cnt <= 72)
            std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
        else
            std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
    }
    else
    {
        /* 其他比例按通用处理 */
        if (s_pwm_cnt <= s_heat_pwr)
            std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);
        else
            std_gpio_set_pin(HEAT_PORT, HEAT_PIN);
    }
}
