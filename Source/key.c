/**
 * @file    key.c
 * @brief   SC09 按键扫描实现（两阶段扫描版）
 * @note    4 个 IO 扫描独立键与组合键
 *          阶段1: 全输入+上拉 → 检测独立按键（KEY → GND）
 *          阶段2: 轮流输出低电平 → 检测组合按键（KEY_A 短接 KEY_B）
 *          防误判: 仅在阶段1为高、阶段2变低的引脚才算组合键
 *          低电平有效，开关机（KEY3+KEY4）长按触发
 */

#include "key.h"

/* ---------- GPIO 动态模式切换辅助（单引脚操作） ---------- */

static void key_pin_input_pu(GPIO_t *port, uint32_t pin)
{
    std_gpio_set_pin_mode(port, pin, GPIO_MODE_INPUT);
    std_gpio_set_pin_pull(port, pin, GPIO_PULLUP);
}

static void key_pin_output_low(GPIO_t *port, uint32_t pin)
{
    std_gpio_set_pin_mode(port, pin, GPIO_MODE_OUTPUT);
    std_gpio_set_pin_output_type(port, pin, GPIO_OUTPUT_PUSHPULL);
    std_gpio_reset_pin(port, pin);
}

static void key_all_input(void)
{
    key_pin_input_pu(KEY_TEMP_PLUS_PORT, KEY_TEMP_PLUS_PIN);  /* KEY1 / PA4 */
    key_pin_input_pu(KEY_TIME_PLUS_PORT, KEY_TIME_PLUS_PIN);  /* KEY4 / PB2 */
    key_pin_input_pu(KEY_COMBO_PORT,    KEY_COMBO_PIN);       /* KEY3 / PA1 */
    key_pin_input_pu(KEY_GZ_PORT,       KEY_GZ_PIN);          /* KEY2 / PA3 */
}

/* ---------- 两阶段扫描：一次调用完成全部检测 ---------- */

/**
 * @brief  两阶段按键扫描，直接返回按键 ID
 * @note   阶段1: 全输入上拉，读独立按键
 *         阶段2: 轮流输出 LOW 扫描组合按键
 *         组合键优先于独立键
 */
static KeyID_t key_scan_raw(void)
{
    uint8_t p1;           /* bit0=KEY1, bit1=KEY4, bit2=KEY2, bit3=KEY3 */
    KeyID_t result = KEY_NONE;

    /* ===== 阶段1: 全输入 + 上拉，检测独立按键 ===== */
    key_all_input();
    std_delayus(5);       /* 等待 GPIO 电平稳定 */

    p1 = 0;
    if (!std_gpio_get_input_pin(KEY_TEMP_PLUS_PORT, KEY_TEMP_PLUS_PIN))  p1 |= 0x01; /* KEY1 / PA4 */
    if (!std_gpio_get_input_pin(KEY_TIME_PLUS_PORT, KEY_TIME_PLUS_PIN))  p1 |= 0x02; /* KEY4 / PB2 */
    if (!std_gpio_get_input_pin(KEY_GZ_PORT,       KEY_GZ_PIN))          p1 |= 0x04; /* KEY2 / PA3 */
    if (!std_gpio_get_input_pin(KEY_COMBO_PORT,    KEY_COMBO_PIN))       p1 |= 0x08; /* KEY3 / PA1 */

    /* ===== 阶段2-轮1: KEY3(PA1) 输出 LOW，扫描组合键 ===== */
    key_pin_output_low(KEY_COMBO_PORT, KEY_COMBO_PIN);
    key_pin_input_pu(KEY_TIME_PLUS_PORT, KEY_TIME_PLUS_PIN);
    key_pin_input_pu(KEY_TEMP_PLUS_PORT, KEY_TEMP_PLUS_PIN);
    key_pin_input_pu(KEY_GZ_PORT, KEY_GZ_PIN);
    std_delayus(5);

    /* 仅当阶段1为高、阶段2变低，才判定为组合键 */
    if (!(p1 & 0x02) && !std_gpio_get_input_pin(KEY_TIME_PLUS_PORT, KEY_TIME_PLUS_PIN))
        result = KEY_POWER;                                    /* KEY3+KEY4 → 开关 */
    else if (!(p1 & 0x01) && !std_gpio_get_input_pin(KEY_TEMP_PLUS_PORT, KEY_TEMP_PLUS_PIN))
        result = KEY_TEMP_MINUS;                               /* KEY3+KEY1 → 温度- */
#if 0  /* 新版取消 KEY3+KEY2 组合键功能。 */
    else if (!(p1 & 0x04) && !std_gpio_get_input_pin(KEY_GZ_PORT, KEY_GZ_PIN))
        result = KEY_CCB;                                      /* KEY3+KEY2 → 已停用 */
#endif

    /* ===== 阶段2-轮2: KEY4(PB2) 输出 LOW，扫描 KEY2 ===== */
    if (result == KEY_NONE)
    {
        key_pin_output_low(KEY_TIME_PLUS_PORT, KEY_TIME_PLUS_PIN);
        key_pin_input_pu(KEY_TEMP_PLUS_PORT, KEY_TEMP_PLUS_PIN);
        key_pin_input_pu(KEY_COMBO_PORT,    KEY_COMBO_PIN);
        key_pin_input_pu(KEY_GZ_PORT,       KEY_GZ_PIN);
        std_delayus(5);

        if (!(p1 & 0x04) && !std_gpio_get_input_pin(KEY_GZ_PORT, KEY_GZ_PIN))
            result = KEY_TIME_MINUS;                           /* KEY4+KEY2 → 时间- */
    }

    /* ===== 恢复全输入 + 上拉 ===== */
    key_all_input();

    /* ===== 无组合键则返回独立按键 ===== */
    if (result == KEY_NONE)
    {
        if (p1 & 0x01)      result = KEY_TEMP_PLUS;            /* KEY1 独立 → 温度+ */
        else if (p1 & 0x02) result = KEY_TIME_PLUS;            /* KEY4 独立 → 时间+ */
#if 0  /* 新版取消 KEY2 独立按键功能；KEY2 仍用于 KEY4+KEY2 时间减。 */
        else if (p1 & 0x04) result = KEY_GZ;                   /* KEY2 独立 → 已停用 */
#endif
        else if (p1 & 0x08) result = KEY_HUMIDITY;             /* KEY3 独立 → 湿度显示切换 */
    }

    return result;
}

/* ---------- 消抖状态机 ---------- */

static KeyState_t s_key_state      = KEY_STATE_IDLE;
static KeyID_t    s_current_key    = KEY_NONE;
static uint8_t    s_debounce_cnt   = 0;
static uint16_t   s_press_duration = 0;

/* 调试变量：Watch 窗口可观察当前检出的原始按键 ID */
volatile uint8_t g_key_raw_bitmap = 0;

void key_init(void)
{
    /* 引脚已在 gpio_init() 中统一初始化为输入+上拉，
       两阶段扫描时动态切换模式，不需额外初始化 */
    (void)0;
}

KeyID_t key_scan(void)
{
    KeyID_t raw = key_scan_raw();
    KeyID_t trig_key = KEY_NONE;

    g_key_raw_bitmap = (uint8_t)raw;  /* 调试用 */

    switch (s_key_state)
    {
		case KEY_STATE_IDLE:
			if (raw != KEY_NONE)
			{
				s_current_key    = raw;
				s_debounce_cnt   = 1;     /* 第1次命中 */
				s_press_duration = 0;
				s_key_state      = KEY_STATE_PRESS_DEBOUNCE;
			}
			break;

		case KEY_STATE_PRESS_DEBOUNCE:
			if (raw != KEY_NONE)
			{
				/* 消抖期间允许按键变化（如独立键→组合键的过渡过程） */
				if (raw != s_current_key)
				{
					s_current_key  = raw;
					s_debounce_cnt = 1;   /* 按键变了，重新计数 */
				}
				else if (++s_debounce_cnt >= DEBOUNCE_TIME)
				{
					/* 消抖完成，进入稳定按下 */
					s_key_state      = KEY_STATE_PRESSED;
					s_press_duration = 0;

					/* 非电源键消抖完成后立即触发，电源键等长按 */
					if (s_current_key != KEY_POWER)
						trig_key = s_current_key;
				}
			}
			else
			{
				/* 消抖期间全部释放 → 回到空闲 */
				s_key_state   = KEY_STATE_IDLE;
				s_current_key = KEY_NONE;
			}
			break;

		case KEY_STATE_PRESSED:
			if (raw != KEY_NONE)
			{
				if (raw != s_current_key)
				{
					/* 按键组合发生变化（如先按温度+再按组合键形成温度-），
					   重新消抖解码 */
					s_current_key    = raw;
					s_debounce_cnt   = 1;
					s_press_duration = 0;
					s_key_state      = KEY_STATE_PRESS_DEBOUNCE;
				}
				else
				{
					s_press_duration++;

					if (s_current_key == KEY_POWER)
					{
						/* 电源键长按 2s 触发 */
						if (s_press_duration >= POWER_LONG_TIME)
						{
							trig_key    = KEY_POWER;
							s_key_state = KEY_STATE_LONG_PRESS_TRIG;
						}
					}
					else if (s_press_duration >= LONG_PRESS_TIME)
					{
						/* 加减键长按连发：1s 后每 200ms 触发一次 */
						if (s_current_key == KEY_TEMP_PLUS  ||
							s_current_key == KEY_TIME_PLUS  ||
							s_current_key == KEY_TEMP_MINUS ||
							s_current_key == KEY_TIME_MINUS)
						{
							trig_key         = s_current_key;
							s_press_duration = LONG_PRESS_TIME - 20; /* 200ms 后再次触发 */
						}
					}
				}
			}
			else
			{
				/* 全部释放，进入释放消抖 */
				s_debounce_cnt = 0;
				s_key_state    = KEY_STATE_RELEASE_DEBOUNCE;
			}
			break;

		case KEY_STATE_LONG_PRESS_TRIG:
			/* 电源长按已触发，等释放 */
			if (raw == KEY_NONE)
			{
				s_debounce_cnt = 0;
				s_key_state    = KEY_STATE_RELEASE_DEBOUNCE;
			}
			break;

		case KEY_STATE_RELEASE_DEBOUNCE:
			if (raw == KEY_NONE)
			{
				if (++s_debounce_cnt >= DEBOUNCE_TIME)
				{
					s_key_state      = KEY_STATE_IDLE;
					s_current_key    = KEY_NONE;
					s_press_duration = 0;
				}
			}
			else
			{
				/* 释放过程中又有按键，重新消抖 */
				s_current_key    = raw;
				s_debounce_cnt   = 1;
				s_press_duration = 0;
				s_key_state      = KEY_STATE_PRESS_DEBOUNCE;
			}
			break;

		default:
			s_key_state = KEY_STATE_IDLE;
			break;
    }

    return trig_key;
}

/* 按键是否处于稳定按下状态（用于即时点亮指示灯） */
uint8_t key_is_pressed(void)
{
    return (s_key_state == KEY_STATE_PRESSED ||
            s_key_state == KEY_STATE_LONG_PRESS_TRIG);
}
