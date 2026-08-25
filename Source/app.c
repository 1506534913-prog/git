/**
 * @file    app.c
 * @brief   SC09 应用层实现
 * @note    状态机、按键动作、显示刷新、掉电记忆
 */

#include "app.h"
#include "key.h"
#include "heat.h"
#include "ntc.h"
#include "aht20.h"
#include "smg.h"
#include "beep.h"
#include "flash.h"
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
#include "ccb.h"
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
#include "gz.h"
#endif

/* ========== Flash 存储地址 ========== */
#define SAVE_ADDR               FLASH_ERASE_PROGRAM_ADDR
#define SAVE_MAGIC              0xA5A5A5A5

/* 实时温度显示来源：1=AHT20，0=NTC。以后切换只需修改这里。 */
#define DISPLAY_TEMP_USE_AHT20  1

/* ========== 全局变量 ========== */
uint8_t g_on_off = 0;
uint8_t g_temp_set = TEMP_GEAR_DEFAULT;
uint8_t g_time_set = TIME_GEAR_DEFAULT;
uint8_t g_time_remain = TIME_GEAR_DEFAULT;
uint8_t g_temp_real = 0;
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
CcbMode_t g_ccb_mode = CCB_MODE_OFF;
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
GzMode_t g_gz_mode = GZ_MODE_7_8HZ;
#endif
ErrorCode_t g_error = ERR_NONE;
uint8_t g_led_key_on = 0;

/* ========== 内部变量 ========== */
static uint8_t s_time_1s_cnt = 0;
static uint16_t s_time_off_sec = 0;
static uint8_t s_save_delay = 0;
static uint8_t s_disp_temp_set = 0;     /* 1: 显示设定温度，0: 显示实时温度 */
static uint8_t s_disp_time_set = 0;     /* 1: 显示设定时间，0: 显示剩余时间 */
static uint8_t s_disp_humidity = 0;     /* 1: GRID7/GRID6 优先显示湿度 */
static uint8_t s_disp_temp_cnt = 0;     /* 温度显示独立计时 */
static uint8_t s_disp_time_cnt = 0;     /* 时间显示独立计时 */
static uint8_t s_4hour_cnt = 0;
static uint16_t s_4hour_sec = 0;
static uint8_t s_temp_39_flag = 0;
static uint8_t s_startup_cnt = 0;       /* 上电延时 2s，等 ADC 稳定 */
static uint8_t s_beep_err_tick = 0;     /* 错误蜂鸣 100ms 计数 */
static uint8_t s_beep_err_phase = 0;    /* 0=静音, 1=鸣响 */
static uint8_t s_led_key_timer = 0;     /* 按键灯 5s 计时（100ms 单位） */
#define LED_KEY_TIMEOUT   50            /* 5s */
static uint8_t s_heat_blink_cnt = 0;    /* 加热闪烁计数器 0~9，1Hz */
static uint8_t s_aht20_sample_cnt = 9;  /* 100ms 单位，启动后尽快发起首次测量 */
static uint8_t s_aht20_waiting = 0;     /* 1: 已发命令，等待下一次100ms任务读取 */

/* CCB 30 分钟运行限制 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
#define CCB_RUNTIME_MAX     18110       /* 30 分钟 = 18110 × 100ms（补偿 10s 偏移） */
static uint16_t s_ccb_runtime_cnt = 0;  /* CCB 剩余运行时间（100ms 单位） */
#endif

/* ========== 私有函数声明 ========== */
static void app_param_load(void);
static void app_param_save_internal(void);
static void app_update_heat(void);
static uint8_t app_get_display_temperature(void);
static void app_show_off(void);
static void app_show_on(void);
static void app_show_error(void);

/* ========== 初始化 ========== */
void app_init(void)
{
    app_param_load();

    g_on_off = 0;
    g_error = ERR_NONE;
    s_time_off_sec = 0;
    s_save_delay = 0;
    s_disp_temp_set = 0;
    s_disp_time_set = 0;
    s_disp_humidity = 0;
    s_disp_temp_cnt = 0;
    s_disp_time_cnt = 0;
    s_4hour_cnt = 0;
    s_4hour_sec = 0;
    s_temp_39_flag = 0;
    s_startup_cnt = 0;
    s_beep_err_tick = 0;
    s_beep_err_phase = 0;

    heat_set_power(0);
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    ccb_set_mode(CCB_MODE_OFF);
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    gz_set_mode(GZ_MODE_OFF);
#endif

    /* 上电全亮自检 */
    smg_show(2);
	std_gpio_reset_pin(GPIOB, GPIO_PIN_1);
    std_delayms(500);
    smg_show(0);
	std_gpio_set_pin(GPIOB, GPIO_PIN_1);
    std_delayms(200);

    /* 开机响 100ms */
    beep_set(BEEP_STARTUP_MS);
}

/* ========== 参数加载 ========== */
static void app_param_load(void)
{
    uint32_t read_buf[2];

    flash_read_array(SAVE_ADDR, read_buf, 2);

    if (read_buf[0] == SAVE_MAGIC)
    {
        g_temp_set = (uint8_t)(read_buf[1] & 0xFF);
        g_time_set = (uint8_t)((read_buf[1] >> 8) & 0xFF);
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
        g_ccb_mode = (CcbMode_t)((read_buf[1] >> 16) & 0xFF);
#endif
    }
    else
    {
        g_temp_set = TEMP_GEAR_DEFAULT;
        g_time_set = TIME_GEAR_DEFAULT;
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
        g_ccb_mode = CCB_MODE_7_8HZ;
#endif
    }

    if (g_temp_set > TEMP_GEAR_MAX || g_temp_set < TEMP_GEAR_MIN)
        g_temp_set = TEMP_GEAR_DEFAULT;

    if (g_time_set > TIME_GEAR_MAX || g_time_set < TIME_GEAR_MIN)
        g_time_set = TIME_GEAR_DEFAULT;

#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    if (g_ccb_mode > CCB_MODE_12HZ)
        g_ccb_mode = CCB_MODE_7_8HZ;
#endif

    g_time_remain = g_time_set;
}

/* ========== 参数保存 ========== */
static void app_param_save_internal(void)
{
    uint32_t write_buf[2];

    write_buf[0] = SAVE_MAGIC;
    write_buf[1] = ((uint32_t)g_time_set << 8) |
                   (uint32_t)g_temp_set;

    flash_write_array(SAVE_ADDR, write_buf, 2);
}

void app_param_save(void)
{
    s_save_delay = 25;  /* 2.5s 后保存 */
}

/* ========== 开关机 ========== */
void app_power_on(void)
{
    g_on_off = 1;
    g_error = ERR_NONE;
    g_time_remain = g_time_set;
    s_time_off_sec = 0;
    s_4hour_cnt = 0;
    s_4hour_sec = 0;
    s_temp_39_flag = 0;
    s_disp_temp_set = 1;
    s_disp_time_set = 1;
    s_disp_humidity = 0;
    s_disp_temp_cnt = 0;
    s_disp_time_cnt = 0;
    s_beep_err_tick = 0;
    s_beep_err_phase = 0;
    s_led_key_timer = LED_KEY_TIMEOUT;   /* 开机按键灯亮 5s */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    s_ccb_runtime_cnt = CCB_RUNTIME_MAX; /* CCB 30 分钟计时 */
#endif

    /* 默认值 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    g_ccb_mode = CCB_MODE_7_8HZ;
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    g_gz_mode = GZ_MODE_7_8HZ;
#endif

#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    ccb_set_mode(g_ccb_mode);
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    gz_set_mode(g_gz_mode);
#endif

    beep_set(BEEP_STARTUP_MS);
    app_param_save();
}

void app_power_off(void)
{
    g_on_off = 0;
    g_error = ERR_NONE;
    s_disp_humidity = 0;

    heat_set_power(0);
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    ccb_set_mode(CCB_MODE_OFF);
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    gz_set_mode(GZ_MODE_OFF);
#endif

    s_led_key_timer = 0;   /* 关机清除按键灯计时 */

    //app_param_save();
}

/* ========== 按键动作 ========== */
void app_key_action(KeyID_t key)
{
    if (g_error != ERR_NONE && key != KEY_POWER)
    {
        /* 故障状态下只允许开关机 */
        return;
    }

    switch (key)
    {
        case KEY_POWER:
            if (g_on_off)
                app_power_off();
            else
                app_power_on();
            break;

        case KEY_TEMP_PLUS:
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                {
                    s_disp_temp_set = 1;
                    s_disp_temp_cnt = 0;
                    break;
                }
                if (g_temp_set >= TEMP_GEAR_MAX)
                    g_temp_set = TEMP_GEAR_MIN;
                else
                    g_temp_set++;
                s_temp_39_flag = 0;
                s_4hour_sec = 0;
                s_disp_temp_set = 1;
                s_disp_temp_cnt = 0;
                app_param_save();
            }
            break;

        case KEY_TEMP_MINUS:
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                {
                    s_disp_temp_set = 1;
                    s_disp_temp_cnt = 0;
                    break;
                }
                if (g_temp_set <= TEMP_GEAR_MIN)
                    g_temp_set = TEMP_GEAR_MAX;
                else
                    g_temp_set--;
                s_temp_39_flag = 0;
                s_4hour_sec = 0;
                s_disp_temp_set = 1;
                s_disp_temp_cnt = 0;
                app_param_save();
            }
            break;

        case KEY_TIME_PLUS:
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                {
                    s_disp_time_set = 1;
                    s_disp_time_cnt = 0;
                    break;
                }
                if (g_time_set >= TIME_GEAR_MAX)
                    g_time_set = TIME_GEAR_MIN;
                else
                    g_time_set++;
                g_time_remain = g_time_set;
                s_time_off_sec = 0;
                s_disp_time_set = 1;
                s_disp_time_cnt = 0;
                app_param_save();
            }
            break;

        case KEY_TIME_MINUS:
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                {
                    s_disp_time_set = 1;
                    s_disp_time_cnt = 0;
                    break;
                }
                if (g_time_set <= TIME_GEAR_MIN)
                    g_time_set = TIME_GEAR_MAX;
                else
                    g_time_set--;
                g_time_remain = g_time_set;
                s_time_off_sec = 0;
                s_disp_time_set = 1;
                s_disp_time_cnt = 0;
                app_param_save();
            }
            break;

        case KEY_HUMIDITY:
            if (g_on_off)
            {
                /* 短按切换一次；该键不在长按连发名单中，按住不会重复切换。 */
                s_disp_humidity = !s_disp_humidity;
            }
            break;

        case KEY_CCB:
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                    break;
                if (g_ccb_mode >= CCB_MODE_12HZ)
                    g_ccb_mode = CCB_MODE_OFF;
                else
                    g_ccb_mode++;
                ccb_set_mode(g_ccb_mode);

                /* 切换到有效模式时刷新 30 分钟计时 */
                if (g_ccb_mode != CCB_MODE_OFF)
                    s_ccb_runtime_cnt = CCB_RUNTIME_MAX;

                app_param_save();
            }
#endif
            break;

        case KEY_GZ:
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
            if (g_on_off)
            {
                if (s_led_key_timer == 0)
                    break;
                if (g_gz_mode >= GZ_MODE_ON)
                    g_gz_mode = GZ_MODE_OFF;
                else
                    g_gz_mode++;
                gz_set_mode(g_gz_mode);
            }
#endif
            break;

        default:
            break;
    }
}

/* ========== 加热功率更新 ========== */
static void app_update_heat(void)
{
    uint8_t pwr = 0;

    if (!g_on_off || g_error != ERR_NONE)
    {
        heat_set_power(0);
        return;
    }

    if (g_temp_real >= g_temp_set + 1)
        pwr = HEAT_PWR_OFF;
    else if (g_temp_real >= g_temp_set)
        pwr = HEAT_PWR_LOW;
    else if (g_temp_real >= g_temp_set - 1)
        pwr = HEAT_PWR_MID;
    else
        pwr = HEAT_PWR_MAX;

    heat_set_power(pwr);
}

/*
 * 返回数码管使用的最终整数温度。
 * 这里只控制显示来源；加热控制和安全保护继续使用NTC的 g_temp_real。
 */
static uint8_t app_get_display_temperature(void)
{
#if DISPLAY_TEMP_USE_AHT20
    int16_t temperature;

    /* 首批AHT20滤波数据未完成前，暂用NTC，避免开机显示00。 */
    if (!aht20_filter_is_ready())
        return ntc_get_final_temperature();

    temperature = aht20_get_temperature();
    if (temperature < 0)
        temperature = 0;
    if (temperature > 99)
        temperature = 99;

    return (uint8_t)temperature;
#else
    return ntc_get_final_temperature();
#endif
}

/* ========== 10ms 任务：按键扫描 ========== */
void app_task_10ms(void)
{
    KeyID_t key = key_scan();

    if (key != KEY_NONE)
    {
        app_key_action(key);
        if (g_on_off)
            s_led_key_timer = LED_KEY_TIMEOUT;   /* 按任意键重置 5s */
    }
}

/* ========== 100ms 任务：ADC、状态、显示 ========== */
void app_task_100ms(void)
{
    /* ADC 采样与保护 */
    ntc_task_100ms();
    g_temp_real = ntc_get_temperature();

    /*
     * AHT20 非阻塞采样：约每 1s 发一次命令，下一次100ms任务读取。
     * 避免原阻塞式接口的 80ms 延时影响按键扫描。
     */
    if (s_aht20_waiting)
    {
        if ((aht20_read_measurement() == 0) &&
            !aht20_filter_is_ready())
        {
            /* 首批5点滤波尚未完成，下一周期立即继续采样。 */
            s_aht20_sample_cnt = 9;
        }
        else
        {
            s_aht20_sample_cnt = 0;
        }
        s_aht20_waiting = 0;
    }
    else if (++s_aht20_sample_cnt >= 10)
    {
        s_aht20_sample_cnt = 0;
        if (aht20_start_measurement() == 0)
            s_aht20_waiting = 1;
    }

    /* 上电延时 1s 等 ADC 稳定后才检测错误 */
    if (s_startup_cnt < 10)
    {
        s_startup_cnt++;
    }
    else
    {
        ErrorCode_t prev_error = g_error;

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC 和 E2 过流判断 */
        if (ntc_is_overcurrent())
        {
            if (g_on_off) app_power_off();
            g_error = ERR_OC;
        }
#endif
/* 临时调试：屏蔽 NTC 电压越界（未接、断路或短路）E3 报警。 */
#if 0
        if (ntc_is_short())
        {
            if (g_on_off) app_power_off();
            g_error = ERR_NTC;
        }
#endif
        if (ntc_is_overheat())
        {
            if (g_on_off) app_power_off();
            g_error = ERR_HOT;
        }

        /* 错误消失时清除状态并停止蜂鸣 */
        if (g_error != ERR_NONE && g_error == prev_error &&
            !ntc_is_overheat())
        {
            g_error = ERR_NONE;
            beep_off();
        }

        /* 错误刚出现时立即鸣响 */
        if (g_error != ERR_NONE && prev_error == ERR_NONE)
        {
            s_beep_err_tick = 0;
            s_beep_err_phase = 1;
            beep_on();
        }

        /* 错误蜂鸣：1s 响、1s 停循环 */
        if (g_error != ERR_NONE)
        {
            if (++s_beep_err_tick >= 10)    /* 10 * 100ms = 1s */
            {
                s_beep_err_tick = 0;
                s_beep_err_phase = !s_beep_err_phase;
                if (s_beep_err_phase)
                    beep_on();
                else
                    beep_off();
            }
        }
        else
        {
            s_beep_err_tick = 0;
            s_beep_err_phase = 0;
        }
    }

    /* 加热控制 */
    app_update_heat();

    /* 时间倒计时 */
    if (g_on_off)
    {
        if (++s_time_1s_cnt >= 10)
        {
            s_time_1s_cnt = 0;
            s_time_off_sec++;

            if (s_time_off_sec >= 3622)   /* 补偿 ~10s/30min */
            {
                s_time_off_sec = 0;
                if (g_time_remain > 0)
                    g_time_remain--;

                if (g_time_remain == 0)
                    app_power_off();
            }
        }
    }

    /* 超长波 30 分钟运行限制 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    if (g_on_off && g_ccb_mode != CCB_MODE_OFF)
    {
        if (s_ccb_runtime_cnt > 0)
        {
            s_ccb_runtime_cnt--;
            if (s_ccb_runtime_cnt == 0)
            {
                g_ccb_mode = CCB_MODE_OFF;
                ccb_set_mode(CCB_MODE_OFF);
                //app_param_save();
            }
        }
    }
#endif

    /* 4 小时 39 度逻辑 */
    if (g_on_off && !s_temp_39_flag && g_temp_set >= 46 && g_temp_set <= 60)
    {
        if (++s_4hour_cnt >= 10)
        {
            s_4hour_cnt = 0;
            if (++s_4hour_sec >= 14488) /* 4h，补偿 ~10s/30min */
            {
                s_4hour_sec = 0;
                g_temp_set = 39;
                s_temp_39_flag = 1;
                //app_param_save();
            }
        }
    }

    /* 设定温度显示延时（独立） */
    if (s_disp_temp_set)
    {
        if (++s_disp_temp_cnt >= 50) /* 5s */
        {
            s_disp_temp_cnt = 0;
            s_disp_temp_set = 0;
        }
    }

    /* 设定时间显示延时（独立） */
    if (s_disp_time_set)
    {
        if (++s_disp_time_cnt >= 50) /* 5s */
        {
            s_disp_time_cnt = 0;
            s_disp_time_set = 0;
        }
    }

    /* 掉电保存 */
    if (s_save_delay > 0)
    {
        s_save_delay--;
        if (s_save_delay == 0)
        {
            app_param_save_internal();
        }
    }

    /* 按键灯计时 */
    if (s_led_key_timer > 0)
        s_led_key_timer--;

    /* 加热指示灯 1Hz 闪烁计数 */
    if (++s_heat_blink_cnt >= 10)
        s_heat_blink_cnt = 0;

    /* 显示刷新 */
    app_display_update();
}

/* ========== 显示刷新 ========== */
void app_display_update(void)
{
    if (g_error != ERR_NONE)
    {
        app_show_error();
        return;
    }

    if (g_on_off)
    {
        app_show_on();
    }
    else
    {
        app_show_off();
    }
}

static void app_show_off(void)
{
    smg_show(0);

    /* 关机状态：按键灯灭，电源灯红，光子2灭 */
    std_gpio_set_pin(GPIOB, GPIO_PIN_1);     /* PB4 按键灯灭 */
    //std_gpio_reset_pin(GPIOB, GPIO_PIN_5);   /* PB5 电源灯红 */
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    std_gpio_reset_pin(GZ_AM2_PORT, GZ_AM2_PIN);  /* 光子2灭 */
#endif
}

static void app_show_on(void)
{
    uint8_t disp_temp;

    clear_data();

    /* 温度显示：设定温度或实时温度 */
    if (s_disp_temp_set || s_temp_39_flag)
        disp_temp = g_temp_set;
    else
        disp_temp = app_get_display_temperature();

    if (s_disp_humidity)
    {
        uint8_t humidity = aht20_get_humidity();

        /* 两位数码管最多显示99；100.0%RH按99%显示。 */
        if (humidity > 99)
            humidity = 99;
        add_humidity((uint8_t)humidity);
    }
    else
    {
        add_smg1_2(disp_temp);
    }
    add_smg3_4(s_disp_time_set ? g_time_set : g_time_remain);

    /* LED65（GRID2/SEG6）：加热中1Hz闪烁，达到设定温度后恒亮。 */
    if (g_temp_real >= g_temp_set)
        add_ms(2, 1);
    else
        add_ms(2, (s_heat_blink_cnt < 5) ? 1 : 0);

    /* 开机常亮指示 */
    add_ms(1, 1);   /* 63 常亮 */
    add_ms(3, 1);   /* 67 常亮 */

    /* 光子指示 */
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    if (g_gz_mode == GZ_MODE_7_8HZ)
        add_gz(1);
    else if (g_gz_mode == GZ_MODE_ON)
        add_gz(2);
    else
        add_gz(0);
#endif

    /* 超长波指示 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    if (g_ccb_mode == CCB_MODE_7_8HZ)
        add_ccb(2);
    else if (g_ccb_mode == CCB_MODE_12HZ)
        add_ccb(1);
#endif

    smg_show(1);

    /* 指示灯与数码管同步刷新 */
    if (s_led_key_timer > 0)
        std_gpio_reset_pin(GPIOB, GPIO_PIN_1);   /* PB1 按键灯亮 */
    else
        std_gpio_set_pin(GPIOB, GPIO_PIN_1);     /* PB1 按键灯灭 */
    std_gpio_set_pin(GPIOB, GPIO_PIN_5);         /* PB5 电源灯绿 */
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    std_gpio_set_pin(GZ_AM2_PORT, GZ_AM2_PIN);    /* 光子2常亮 */
#endif
}

static void app_show_error(void)
{
    clear_data();

#if 0  /* 新版硬件已取消 ADC_INA_HOT/OC_ADC 和 E2 显示 */
    if (g_error == ERR_OC)
        add_smg1_2(DISP_ERR_OC);
#endif
    if (g_error == ERR_NTC)
        add_smg1_2(DISP_ERR_NTC);
    else if (g_error == ERR_HOT)
        add_smg1_2(DISP_ERR_HOT);

    smg_show(1);
}
