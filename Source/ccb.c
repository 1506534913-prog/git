/**
 * @file    ccb.c
 * @brief   超长波驱动实现
 * @note    PB5 / PA4 输出 7.83Hz / 12Hz 交替波形
 */

#include "ccb.h"

static CcbMode_t s_ccb_mode = CCB_MODE_OFF;
static uint16_t s_ccb_cnt = 0;

/* 7.83Hz = 128ms 周期；在 1ms 任务中分 128 步（1000/128=7.8125Hz） */
#define CCB_78_PERIOD       128
#define CCB_78_HALF         64

/* 12Hz = 84ms 周期（1000/84=11.905Hz） */
#define CCB_12_PERIOD       84
#define CCB_12_HALF         42

void ccb_init(void)
{
    s_ccb_mode = CCB_MODE_OFF;
    s_ccb_cnt = 0;
    std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);
    std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
}

void ccb_set_mode(CcbMode_t mode)
{
    s_ccb_mode = mode;
    s_ccb_cnt = 0;
    std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);
    std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
}

void ccb_task_1ms(void)
{
    if (s_ccb_mode == CCB_MODE_OFF)
    {
        std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);
        std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
        return;
    }

    if (s_ccb_mode == CCB_MODE_7_8HZ)
    {
        if (++s_ccb_cnt >= CCB_78_PERIOD)
            s_ccb_cnt = 0;

        if (s_ccb_cnt >= CCB_78_HALF)
        {
            std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);
            std_gpio_set_pin(CCB_PORT2, CCB_PIN2);
        }
        else
        {
            std_gpio_set_pin(CCB_PORT1, CCB_PIN1);
            std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
        }
    }
    else if (s_ccb_mode == CCB_MODE_12HZ)
    {
        if (++s_ccb_cnt >= CCB_12_PERIOD)
            s_ccb_cnt = 0;

        if (s_ccb_cnt >= CCB_12_HALF)
        {
            std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);
            std_gpio_set_pin(CCB_PORT2, CCB_PIN2);
        }
        else
        {
            std_gpio_set_pin(CCB_PORT1, CCB_PIN1);
            std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
        }
    }
}
