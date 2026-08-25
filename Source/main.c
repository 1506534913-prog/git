/**
 * @file    main.c
 * @brief   SC09 温控器主程序
 * @note    基于华大半导体 CIU32F003 (Cortex-M0+, 48MHz)
 */

#include "main.h"

/* ========== 全局标志 ========== */
volatile uint8_t g_tick_1ms_flag = 0;
volatile uint8_t g_tick_10ms_flag = 0;
volatile uint8_t g_tick_100ms_flag = 0;
volatile uint32_t g_sys_tick_ms = 0;

static volatile uint8_t s_ms_div = 0;
static volatile uint8_t s_10ms_cnt = 0;
static volatile uint8_t s_100ms_cnt = 0;

/* ========== 系统时钟配置 ========== */
void system_clock_config(void)
{
    std_flash_set_latency(FLASH_LATENCY_1CLK);

    std_rcc_rch_enable();
    while(std_rcc_get_rch_ready() != RCC_CSR1_RCHRDY);

    std_rcc_set_sysclk_source(RCC_SYSCLK_SRC_RCH);
    while(std_rcc_get_sysclk_source() != RCC_SYSCLK_SRC_STATUS_RCH);

    std_rcc_set_ahbdiv(RCC_HCLK_DIV1);
    std_rcc_set_apbdiv(RCC_PCLK_DIV1);
    SystemCoreClock = RCH_VALUE;
}

/* ========== GPIO 初始化 ========== */
void gpio_init(void)
{
    std_gpio_init_t gpio_config = {0};

    /* 数码管、按键、指示灯、加热垫、超长波、光子的 GPIO 时钟 */
    std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOA | RCC_PERIPH_CLK_GPIOB | RCC_PERIPH_CLK_GPIOC);

    /* 按键 IO：输入 + 内部上拉 */
    gpio_config.mode = GPIO_MODE_INPUT;
    gpio_config.pull = GPIO_PULLUP;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;

		/* PA4、PA3、PA1 */
		gpio_config.pin = KEY_TEMP_PLUS_PIN | KEY_GZ_PIN | KEY_COMBO_PIN;
		std_gpio_init(GPIOA, &gpio_config);

		/* PB2 */
		gpio_config.pin = KEY_TIME_PLUS_PIN;
		std_gpio_init(GPIOB, &gpio_config);

    /* 加热垫 PB2：推挽输出，初始高电平（不加热） */
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.pin = HEAT_PIN;
    std_gpio_init(HEAT_PORT, &gpio_config);
    std_gpio_reset_pin(HEAT_PORT, HEAT_PIN);

    /* 超长波 PB5 / PA4：推挽输出，初始低电平 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB）；PB5=LED_POWER，PA4=KEY1 */
    gpio_config.pin = CCB_PIN1;
    std_gpio_init(CCB_PORT1, &gpio_config);
    std_gpio_reset_pin(CCB_PORT1, CCB_PIN1);

    gpio_config.pin = CCB_PIN2;
    std_gpio_init(CCB_PORT2, &gpio_config);
    std_gpio_reset_pin(CCB_PORT2, CCB_PIN2);
#endif

    /* 光子 PA5 / PA6：推挽输出，初始低电平 */
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ），PA5/PA6 保持未使用 */
    gpio_config.pin = GZ_AM1_PIN | GZ_AM2_PIN;
    std_gpio_init(GPIOA, &gpio_config);
    std_gpio_reset_pin(GPIOA, GZ_AM1_PIN);
    std_gpio_reset_pin(GPIOA, GZ_AM2_PIN);
#endif

    /* 按键指示灯 PB1：低电平点亮，初始熄灭 */
    gpio_config.pin = GPIO_PIN_1;
    std_gpio_init(GPIOB, &gpio_config);
    std_gpio_set_pin(GPIOB, GPIO_PIN_1);

    /* 电源指示灯 PB5：推挽输出，初始低电平（红灯） */
    gpio_config.pin = GPIO_PIN_5;
    std_gpio_init(GPIOB, &gpio_config);
    std_gpio_set_pin(GPIOB, GPIO_PIN_5);
}

/* ========== TIM1 初始化：系统时基 + 蜂鸣器 PWM ========== */
void tim1_init(void)
{
    std_gpio_init_t gpio_config = {0};
    std_tim_basic_init_t basic_init = {0};
    std_tim_output_compare_init_t oc_config = {0};

    /* TIM1 时钟 */
    std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_TIM1);

    /* PB7 -> TIM1_CH4 */
    gpio_config.pin = BEEP_PIN;
    gpio_config.mode = GPIO_MODE_ALTERNATE;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = BEEP_TIM_AF;
    std_gpio_init(BEEP_PORT, &gpio_config);

    /* TIM1 基本配置：48MHz / 48 / 333 ≈ 3003Hz（蜂鸣器 ≈2.9kHz） */
    basic_init.prescaler = BEEP_TIM_PSC;
    basic_init.period = BEEP_TIM_ARR;
    basic_init.counter_mode = TIM_COUNTER_MODE_UP;
    basic_init.clock_div = TIM_CLOCK_DTS_DIV1;
    basic_init.repeat_counter = 0;
    std_tim_init(TIM1, &basic_init);

    /* CH4 PWM 模式，高电平有效 */
    oc_config.output_compare_mode = TIM_OUTPUT_MODE_PWM1;
    oc_config.output_state = TIM_OUTPUT_ENABLE;
    oc_config.output_pol = TIM_OUTPUT_POL_HIGH;
    oc_config.pulse = 0;
    std_tim_output_compare_init(TIM1, &oc_config, TIM_CHANNEL_4);

    /* 使能更新中断 */
    std_tim_interrupt_enable(TIM1, TIM_INTERRUPT_UPDATE);

    /* TIM1 高级定时器主输出使能 */
    std_tim_moen_enable(TIM1);

    /* 启动 TIM1 */
    std_tim_enable(TIM1);
}

/* ========== NVIC 初始化 ========== */
void nvic_init(void)
{
    NVIC_EnableIRQ(TIM1_BRK_UP_TRG_COM_IRQn);
    NVIC_SetPriority(TIM1_BRK_UP_TRG_COM_IRQn, 2);
}

/* ========== TIM1 中断服务程序 ========== */
void TIM1_BRK_UP_TRG_COM_IRQHandler(void)
{
    if (std_tim_get_flag(TIM1, TIM_FLAG_UPDATE))
    {
        std_tim_clear_flag(TIM1, TIM_FLAG_UPDATE);

        /* 0.333ms 一次进入（3003Hz），3 分频 = 1.001ms */
        if (++s_ms_div >= TIM1_MS_DIV)
        {
            s_ms_div = 0;
            g_sys_tick_ms++;
            g_tick_1ms_flag = 1;

            /* 蜂鸣器 1ms 任务 */
            beep_task_1ms();

            /* 加热 / 超长波 / 光子 1ms 任务 */
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
            ccb_task_1ms();
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
            gz_task_1ms();
#endif

            /* 10ms 分频 */
            if (++s_10ms_cnt >= 10)
            {
                s_10ms_cnt = 0;
                heat_task_10ms();
                g_tick_10ms_flag = 1;
            }

            /* 100ms 分频 */
            if (++s_100ms_cnt >= 100)
            {
                s_100ms_cnt = 0;
                g_tick_100ms_flag = 1;
            }
        }
    }
}

/* ========== 主函数 ========== */
int main(void)
{
    system_clock_config();
    std_delay_init();
	std_delayms(1000);

    gpio_init();
    smg_init();
    key_init();
    beep_init();
    heat_init();
#if 0  /* 新版硬件已取消 BI_PWM/FI_PWM（CCB） */
    ccb_init();
#endif
#if 0  /* 新版硬件已取消 IRLED1/IRLED2（GZ） */
    gz_init();
#endif
    ntc_init();
    aht20_init();

    app_init();

    tim1_init();
    nvic_init();

    while (1)
    {
        if (g_tick_1ms_flag)
        {
            g_tick_1ms_flag = 0;
        }

        if (g_tick_10ms_flag)
        {
            g_tick_10ms_flag = 0;
            app_task_10ms();
        }

        if (g_tick_100ms_flag)
        {
            g_tick_100ms_flag = 0;
            app_task_100ms();
        }
    }
}
