/**
 * @file    gz.c
 * @brief   光子驱动实现
 * @note    PA5(GZ_AM2) 开机常亮，PA6(GZ_AM1) 受光子键控制 7.83Hz 闪烁
 */

#include "gz.h"

static GzMode_t s_gz_mode = GZ_MODE_7_8HZ;
static uint16_t s_gz_cnt = 0;

/* 7.83Hz = 128ms 周期（1000/128=7.8125Hz） */
#define GZ_78_PERIOD        128
#define GZ_78_HALF          64

void gz_init(void)
{
    s_gz_mode = GZ_MODE_OFF;
    s_gz_cnt = 0;
    std_gpio_reset_pin(GZ_AM1_PORT, GZ_AM1_PIN);
    std_gpio_reset_pin(GZ_AM2_PORT, GZ_AM2_PIN);
}

void gz_set_mode(GzMode_t mode)
{
    s_gz_mode = mode;
    s_gz_cnt = 0;

    if (mode == GZ_MODE_ON)
    {
        std_gpio_set_pin(GZ_AM1_PORT, GZ_AM1_PIN);
    }
    else if (mode == GZ_MODE_OFF)
    {
        std_gpio_reset_pin(GZ_AM1_PORT, GZ_AM1_PIN);
    }
}

void gz_task_1ms(void)
{
    /* GZ_AM2(PA5) 由 app_show_on/off 控制；GZ_AM1(PA6) 由本函数控制 */

    if (s_gz_mode == GZ_MODE_OFF)
    {
        std_gpio_reset_pin(GZ_AM1_PORT, GZ_AM1_PIN);
        return;
    }

    if (s_gz_mode == GZ_MODE_7_8HZ)
    {
        if (++s_gz_cnt >= GZ_78_PERIOD)
            s_gz_cnt = 0;

        if (s_gz_cnt >= GZ_78_HALF)
            std_gpio_reset_pin(GZ_AM1_PORT, GZ_AM1_PIN);
        else
            std_gpio_set_pin(GZ_AM1_PORT, GZ_AM1_PIN);
    }
    else if (s_gz_mode == GZ_MODE_ON)
    {
        std_gpio_set_pin(GZ_AM1_PORT, GZ_AM1_PIN);
    }
}
