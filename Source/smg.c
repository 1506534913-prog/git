/**
 * @file    fish_smg.c
 * @brief   鱼缸24V水泵数码管显示驱动实现
 * @note    基于TM1640数码管驱动芯片，软件模拟I2C协议通信
 *          8字节显存（data_1[0]~data_1[7]），8位数码管
 *
 *          显示布局：
 *          data_1[0]: 第1位 — 电源指示LED（bit0=红灯, bit7=绿灯）
 *          data_1[1]: 第2位 — 空闲
 *          data_1[2]: 第3位 — 档位个位数字段码
 *          data_1[3]: 第4位 — 档位个位数字段码（备用）
 *          data_1[4]: 第5位 — 档位十位指示
 *          data_1[5]: 第6位 — 倒计时十位数字段码
 *          data_1[6]: 第7位 — 倒计时个位数字段码（带小数点）
 *          data_1[7]: 第8位 — 运行指示LED（bit0=运行灯, bit3=运行灯2）
 */

#include "smg.h"
#include "key.h"

/* ========== 段码表（共阴极数码管） ========== */
static const uint8_t table[] = {
    0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f,
    0x77, 0x7c, 0x39, 0x5e, 0x79, 0x71, 0x3e, 0x76, 0x40, 0xf3
};

/* ========== 8字节显存缓冲区 ========== */
static uint8_t data_1[SMG_GRID_COUNT] = {0};

/* ========== 全局变量 ========== */
uint8_t On_Off = 0;
volatile uint8_t smg_time_100ms_flg = 0;

void smg_init(void)
{
    std_gpio_init_t gpio_config = {0};

    std_rcc_gpio_clk_enable(SMG_CLK_RCC | SMG_DIN_RCC);

    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;

    gpio_config.pin = SMG_DIN_PIN;
    std_gpio_init(SMG_DIN_PORT, &gpio_config);

    gpio_config.pin = SMG_CLK_PIN;
    std_gpio_init(SMG_CLK_PORT, &gpio_config);
}

/* ========== 软件I2C底层时序 ========== */

static void i2c_start(void)
{
    std_gpio_set_pin(SMG_CLK_PORT, SMG_CLK_PIN);
    std_gpio_set_pin(SMG_DIN_PORT, SMG_DIN_PIN);
    std_delayus(10);
    std_gpio_reset_pin(SMG_DIN_PORT, SMG_DIN_PIN);
    std_delayus(10);
}

static void i2c_stop(void)
{
    std_gpio_set_pin(SMG_CLK_PORT, SMG_CLK_PIN);
    std_gpio_reset_pin(SMG_DIN_PORT, SMG_DIN_PIN);
    std_delayus(10);
    std_gpio_set_pin(SMG_DIN_PORT, SMG_DIN_PIN);
    std_delayus(10);
}

static void i2c_write_byte(uint8_t oneByte)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        std_gpio_reset_pin(SMG_CLK_PORT, SMG_CLK_PIN);
        std_delayus(5);
        if(oneByte & 0x01)
            std_gpio_set_pin(SMG_DIN_PORT, SMG_DIN_PIN);
        else
            std_gpio_reset_pin(SMG_DIN_PORT, SMG_DIN_PIN);
        std_gpio_set_pin(SMG_CLK_PORT, SMG_CLK_PIN);
        std_delayus(5);
        oneByte >>= 1;
    }
    std_gpio_reset_pin(SMG_CLK_PORT, SMG_CLK_PIN);
    std_gpio_reset_pin(SMG_DIN_PORT, SMG_DIN_PIN);
    std_delayus(5);
}

/* ========== TM1640显示刷新 ========== */

void smg_show(uint8_t n)
{
    uint8_t i;

    i2c_start();
    i2c_write_byte(0x40);
    i2c_stop();

    i2c_start();
    i2c_write_byte(0xC0);
    for(i = 0; i < SMG_GRID_COUNT; i++)
    {
        if(n == 1)
            i2c_write_byte(data_1[i]);
        else if(n == 2)
            i2c_write_byte(0xFF);
        else
            i2c_write_byte(0x00);
    }
    i2c_stop();

    i2c_start();
    i2c_write_byte(SMG_BRIGHTNESS);
    i2c_stop();
}

void clear_data(void)
{
    uint8_t i;
    for(i = 0; i < SMG_GRID_COUNT; i++)
        data_1[i] = 0;
}

void add_smg1_2(unsigned char  num){
     
    uint8_t a,b,c;
	a=num/100;
	b=num%100/10;
	c=num%10;
	
	data_1[1]&=0x80;
	data_1[2]&=0x80;
	
	if(num==201){
	data_1[6]|=table[14];
	data_1[5]|=table[16];
	}else if(num==202){
	data_1[6]|=table[14];
	data_1[5]|=table[12];
	}else if(num==203){
	data_1[6]|=table[14];
	data_1[5]|=table[1];
	}else if(num==204){
	data_1[6]|=table[14];
	data_1[5]|=table[0];
	}else if(num==205){
	data_1[6]|=table[14];
	data_1[5]|=table[17];
	}else {
				if(a==1){
				data_1[7]|=0x60;
				}else  if(a==0){
				data_1[7]&=~0x60;
				}
			
				data_1[6]|=table[b];
				
				data_1[5]|=table[c];
				
			    data_1[5] |=  0x80;  //摄氏度符号
    }
    
}

/**
 * @brief 在 GRID7、GRID6 显示两位湿度，并点亮 LED68 百分号
 * @note  GRID7=data_1[6]，GRID6=data_1[5]；SEG8 为 bit7。
 */
void add_humidity(uint8_t humidity)
{
    if (humidity > 99)
        humidity = 99;

    /* GRID7：十位数字 + SEG8(LED68 百分号)。 */
    data_1[6] = table[humidity / 10] | 0x80;

    /* GRID6：个位数字；SEG8 保持熄灭，避免原温度符号同时点亮。 */
    data_1[5] = table[humidity % 10];
}

void add_smg3_4(unsigned char  num){
     
    uint8_t a,b,c;
	a=num/100;
	b=num%100/10;
	c=num%10;
	
	data_1[3]&=0x80;
	data_1[2]&=0x80;
	
	if(num==211){
	data_1[4]&=0xfc;
	
	data_1[3]|=table[18];
	data_1[2]|=table[18];
	 data_1[2] &=  0x7f;
	}else {
	if(a==1){
	data_1[4]|=0x03;
	}else  if(a==0){
	data_1[4]&=0xfc;
	}
	
	if(b>0){
	data_1[3]|=table[b];
	}else {
	data_1[3]&=0x7f;
	}
	
	
	data_1[2]|=table[c];
    data_1[2] |=  0x80;  //摄氏度符号
    }
}

void add_gz(char num){

	data_1[10] &=  ~0x02;//add_d8(0);
	data_1[10] &=  ~0x04;//add_d11(0);

	/*********************************/

	data_1[9] |=  0x08;//add_d3(1);
	data_1[9] |=  0x01;//add_d4(1);
    

	if(num==1){

		data_1[10] |=  0x02;//add_d8(1);

	}else if(num==2){

		data_1[10] |=  0x04;//add_d11(1);
	}

}

void add_ms(char num,char ok){

	   if(num==1){
							if(ok==1){
							data_1[1] |=  0x10;//add_d63(1);
							}else {
							data_1[1] &=  ~0x10;//add_d63(0);
							}
	   }else if(num==2){
							if(ok==1){
							data_1[1] |=  0x20;//add_d65(1);
							}else {
							data_1[1] &=  ~0x20;//add_d65(0);
							}
	   }else if(num==3){
	   							if(ok==1){
							data_1[1] |=  0x02;//add_d67(1);
							}else {
							data_1[1] &=  ~0x02;//add_d67(0);
					         }
	   }
	

}

void add_ccb(char num){

	data_1[12] &=  ~0x02;//add_d15(0);
	data_1[11] &=  ~0x02;//add_d16(0);
	data_1[11] &=  ~0x10;//add_d17(0);
	
	data_1[12] &=  ~0x04;//add_d18(0);
	data_1[11] &=  ~0x04;//add_d19(0);
	data_1[11] &=  ~0x20;//add_d20(0);
	if(num==2){
	
				data_1[12] |=  0x02;//add_d15(1);
				data_1[11] |=  0x02;//add_d16(1);
				data_1[11] |=  0x10;//add_d17(1);
	}else if(num==1){
	
				data_1[12] |=  0x04;//add_d18(1);
				data_1[11] |=  0x04;//add_d19(1);
				data_1[11] |=  0x20;//add_d20(1);
	}
}
