/**
 * @file    beep.c
 * @brief   蜂鸣器驱动实现
 * @note    PB7(TIM1_CH4) 输出 4kHz PWM
 */

#include "beep.h"

static volatile uint16_t s_beep_ms = 0;

void beep_init(void)
{
    /* TIM1 与 GPIO 已在 tim1_init 中初始化 */
    /* 初始关闭：占空比 0，空闲状态低电平 */
    std_tim_set_ccx_value(TIM1, TIM_CHANNEL_4, 0);
}

void beep_on(void)
{
    std_tim_set_ccx_value(TIM1, TIM_CHANNEL_4, BEEP_DUTY);
}

void beep_off(void)
{
    std_tim_set_ccx_value(TIM1, TIM_CHANNEL_4, 0);
}

void beep_set(uint16_t ms)
{
    s_beep_ms = ms;
    if (ms > 0)
        beep_on();
    else
        beep_off();
}

void beep_task_1ms(void)
{
    if (s_beep_ms > 0)
    {
        if (--s_beep_ms == 0)
        {
            beep_off();
        }
    }
}
