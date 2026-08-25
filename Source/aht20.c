#include "aht20.h"

#define AHT20_SCL_LOW()         std_gpio_reset_pin(AHT20_CLK_PORT, AHT20_CLK_PIN)
#define AHT20_SCL_RELEASE()     std_gpio_set_pin(AHT20_CLK_PORT, AHT20_CLK_PIN)
#define AHT20_SDA_LOW()         std_gpio_reset_pin(AHT20_DIN_PORT, AHT20_DIN_PIN)
#define AHT20_SDA_RELEASE()     std_gpio_set_pin(AHT20_DIN_PORT, AHT20_DIN_PIN)
#define AHT20_SDA_READ()        std_gpio_get_input_pin(AHT20_DIN_PORT, AHT20_DIN_PIN)

/* ========== AHT20 软件 I2C 底层时序 ========== */

static void i2c_aht20_start(void)
{
    AHT20_SDA_RELEASE();
    AHT20_SCL_RELEASE();
    std_delayus(10);

    /* SCL 为高电平时，SDA 由高变低：START。 */
    AHT20_SDA_LOW();
    std_delayus(10);
    AHT20_SCL_LOW();
    std_delayus(10);
}

static void i2c_aht20_stop(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_LOW();
    std_delayus(10);

    AHT20_SCL_RELEASE();
    std_delayus(10);

    /* SCL 为高电平时，SDA 由低变高：STOP。 */
    AHT20_SDA_RELEASE();
    std_delayus(10);
}

/* 主机在接收完一个字节后，向从机发送 ACK。 */
static void iic_ack(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_LOW();
    std_delayus(10);

    AHT20_SCL_RELEASE();
    std_delayus(10);

    AHT20_SCL_LOW();
    AHT20_SDA_RELEASE();
    std_delayus(10);
}

/* 主机在接收最后一个字节后，向从机发送 NACK。 */
static void iic_nack(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_RELEASE();
    std_delayus(10);

    AHT20_SCL_RELEASE();
    std_delayus(10);

    AHT20_SCL_LOW();
    std_delayus(10);
}

/* 返回 0 表示收到 ACK，返回 1 表示未收到 ACK。 */
static uint8_t iic_aht20_wait_ack(void)
{
    uint8_t nack;

    AHT20_SCL_LOW();
    AHT20_SDA_RELEASE();       /* 释放 SDA，由 AHT20 驱动应答位。 */
    std_delayus(10);

    AHT20_SCL_RELEASE();
    std_delayus(10);
    nack = AHT20_SDA_READ() ? 1 : 0;

    AHT20_SCL_LOW();
    std_delayus(10);

    return nack;
}

/* I2C 字节按 MSB 在前发送。 */
static void i2c_aht20_write_byte(uint8_t one_byte)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        AHT20_SCL_LOW();

        if ((one_byte & 0x80) != 0)
            AHT20_SDA_RELEASE();
        else
            AHT20_SDA_LOW();

        std_delayus(10);
        AHT20_SCL_RELEASE();
        std_delayus(10);

        AHT20_SCL_LOW();
        one_byte <<= 1;
    }

    AHT20_SDA_RELEASE();
}

static uint8_t i2c_aht20_read_byte(uint8_t ack)
{
    uint8_t i;
    uint8_t receive = 0;

    AHT20_SDA_RELEASE();       /* 释放 SDA，由 AHT20 输出数据。 */

    for (i = 0; i < 8; i++)
    {
        AHT20_SCL_LOW();
        std_delayus(10);

        AHT20_SCL_RELEASE();
        std_delayus(10);

        receive <<= 1;
        if (AHT20_SDA_READ() != 0)
            receive |= 0x01;

        std_delayus(10);
    }

    AHT20_SCL_LOW();

    if (ack != 0)
        iic_ack();
    else
        iic_nack();

    return receive;
}

/*******************************************************************************
 * 函数名称：aht20_i2c_write
 * 函数功能：向 AHT20 连续写入指定数量的数据
 * 输入参数：data   - 待发送数据的首地址
 *           length - 待发送的字节数
 * 返回值  ：0 - 发送成功，AHT20 每个字节均有应答
 *           1 - 参数错误或 AHT20 未应答
 * 注意事项：本函数会自动发送起始位、AHT20 写地址 0x70 和停止位，
 *           data 中只需放命令数据，不要再次放入设备地址。
 ******************************************************************************/
uint8_t aht20_i2c_write(const uint8_t *data, uint8_t length)
{
    uint8_t i;

    /* 数据地址为空或发送长度为 0，不能进行通信。 */
    if ((data == 0) || (length == 0))
        return 1;

    /* 产生起始信号，然后发送 AHT20 写地址 0x70。 */
    i2c_aht20_start();
    i2c_aht20_write_byte(0x70);

    /* 检查 AHT20 是否应答设备地址。 */
    if (iic_aht20_wait_ack() != 0)
    {
        i2c_aht20_stop();
        return 1;
    }

    /* 按顺序发送命令数据，并检查每个字节的应答。 */
    for (i = 0; i < length; i++)
    {
        i2c_aht20_write_byte(data[i]);

        if (iic_aht20_wait_ack() != 0)
        {
            i2c_aht20_stop();
            return 1;
        }
    }

    /* 全部数据发送完成，释放 I2C 总线。 */
    i2c_aht20_stop();
    return 0;
}

uint8_t aht20_i2c_read(uint8_t *data, uint8_t length)
{
    uint8_t i;

    if ((data == 0) || (length == 0))
        return 1;

    i2c_aht20_start();
    i2c_aht20_write_byte(0x71);

    if (iic_aht20_wait_ack() != 0)
    {
        i2c_aht20_stop();
        return 1;
    }

    for (i = 0; i < length; i++)
    {
        /* 除最后一个字节外，主机均回复 ACK。 */
        data[i] = i2c_aht20_read_byte((i + 1 < length) ? 1 : 0);
    }

    i2c_aht20_stop();
    return 0;
}

void aht20_init(void)
{
    std_gpio_init_t gpio_config = {0};
    uint8_t status = 0;
    uint8_t init_command[3] = {0xBE, 0x08, 0x00};

    std_rcc_gpio_clk_enable(AHT20_CLK_RCC | AHT20_DIN_RCC);

    /* 先把输出锁存器置高，再切换为开漏输出，避免产生低脉冲。 */
    AHT20_SCL_RELEASE();
    AHT20_SDA_RELEASE();

    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_OPENDRAIN;

    gpio_config.pin = AHT20_DIN_PIN;
    std_gpio_init(AHT20_DIN_PORT, &gpio_config);

    gpio_config.pin = AHT20_CLK_PIN;
    std_gpio_init(AHT20_CLK_PORT, &gpio_config);

    AHT20_SCL_RELEASE();
    AHT20_SDA_RELEASE();

    /* AHT20 上电后等待40ms，再检查校准使能状态 Bit3。 */
    std_delayms(40);

    if ((aht20_i2c_read(&status, 1) == 0) &&
        ((status & 0x08) == 0))
    {
        /* 未校准时发送初始化命令 BE 08 00。 */
        (void)aht20_i2c_write(init_command, 3);
        std_delayms(10);
    }
}

//**********************************************************//
//CRC
//校验类型：
//CRC8
////
//多项式：
//X8+X5+X4+1
//Poly:0011 0001 0x31
uint8_t Calc_CRC8(const uint8_t *message, uint8_t num)
{
    uint8_t i;
    uint8_t byte;
    uint8_t crc = 0xFF;

    for (byte = 0; byte < num; byte++)
    {
        crc ^= message[byte];

        for (i = 8; i > 0; i--)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x31;
            else
                crc <<= 1;
        }
    }

    return crc;
}


uint8_t aht20_data[7];//用来读取aht20_data[0]：状态字节
											//aht20_data[1]：湿度 bit19~12
											//aht20_data[2]：湿度 bit11~4
											//aht20_data[3]：高4位是湿度 bit3~0，低4位是温度 bit19~16
											//aht20_data[4]：温度 bit15~8
											//aht20_data[5]：温度 bit7~0
											//aht20_data[6]：CRC 校验值
static int16_t s_aht20_temperature_x10 = 0; /* 温度，单位 0.1℃ */
static uint16_t s_aht20_humidity_x10 = 0;   /* 相对湿度，单位 0.1%RH */
static int16_t s_temperature_buffer[5];
static uint16_t s_humidity_buffer[5];
static uint8_t s_filter_count = 0;
static uint8_t s_filter_ready = 0;

static void aht20_sort_temperature(int16_t *data)
{
    uint8_t i;
    uint8_t j;
    int16_t temp;

    for (i = 0; i < 4; i++)
    {
        for (j = i + 1; j < 5; j++)
        {
            if (data[i] > data[j])
            {
                temp = data[i];
                data[i] = data[j];
                data[j] = temp;
            }
        }
    }
}

static void aht20_sort_humidity(uint16_t *data)
{
    uint8_t i;
    uint8_t j;
    uint16_t temp;

    for (i = 0; i < 4; i++)
    {
        for (j = i + 1; j < 5; j++)
        {
            if (data[i] > data[j])
            {
                temp = data[i];
                data[i] = data[j];
                data[j] = temp;
            }
        }
    }
}

static void aht20_filter_add_sample(int16_t temperature_x10,
                                    uint16_t humidity_x10)
{
    uint8_t i;
    uint8_t temperature_valid_count = 0;
    uint8_t humidity_valid_count = 0;
    int16_t temperature_sorted[5];
    uint16_t humidity_sorted[5];
    int32_t temperature_sum = 0;
    uint32_t humidity_sum = 0;
    int32_t difference;

    s_temperature_buffer[s_filter_count] = temperature_x10;
    s_humidity_buffer[s_filter_count] = humidity_x10;
    s_filter_count++;

    /* 每收集到5组有效数据，执行一次滤波。 */
    if (s_filter_count < 5)
        return;

    for (i = 0; i < 5; i++)
    {
        temperature_sorted[i] = s_temperature_buffer[i];
        humidity_sorted[i] = s_humidity_buffer[i];
    }

    aht20_sort_temperature(temperature_sorted);
    aht20_sort_humidity(humidity_sorted);

    /*
     * 排序后舍去下标0和4的最小、最大值。
     * 中间3个温度若偏离中位数超过10.0℃，也视为异常值。
     */
    for (i = 1; i < 4; i++)
    {
        difference = (int32_t)temperature_sorted[i] - temperature_sorted[2];
        if (difference < 0)
            difference = -difference;

        if (difference <= 100)
        {
            temperature_sum += temperature_sorted[i];
            temperature_valid_count++;
        }
    }

    /* 中间3个湿度若偏离中位数超过20.0%RH，也视为异常值。 */
    for (i = 1; i < 4; i++)
    {
        difference = (int32_t)humidity_sorted[i] - humidity_sorted[2];
        if (difference < 0)
            difference = -difference;

        if (difference <= 200)
        {
            humidity_sum += humidity_sorted[i];
            humidity_valid_count++;
        }
    }

    /* 中位数始终会参与计算，因此有效数量至少为1。 */
    s_aht20_temperature_x10 =
        (int16_t)(temperature_sum / temperature_valid_count);
    s_aht20_humidity_x10 =
        (uint16_t)(humidity_sum / humidity_valid_count);

    s_filter_count = 0;
    s_filter_ready = 1;
}

/* 发送一次测量命令；调用后至少等待 80ms 再读取结果。 */
uint8_t aht20_start_measurement(void)
{
    uint8_t command[3] = {0xAC, 0x33, 0x00};

    return aht20_i2c_write(command, 3);
}

/* 读取并校验一次已经完成的测量结果。 */
uint8_t aht20_read_measurement(void)
{
    uint32_t humidity_raw;
    uint32_t temperature_raw;
    int16_t temperature_x10;
    uint16_t humidity_x10;

    /* 读取状态、温湿度原始数据和 CRC，共7字节。 */
    if (aht20_i2c_read(aht20_data, 7) != 0)
        return 1;

    /* 状态字节 Bit7 为1，表示传感器仍在测量。 */
    if ((aht20_data[0] & 0x80) != 0)
        return 1;

    /* CRC 计算前6字节，并与第7字节比较。 */
    if (Calc_CRC8(aht20_data, 6) != aht20_data[6])
        return 1;

    /* 拼接20位相对湿度原始数据 SRH[19:0]。 */
    humidity_raw = ((uint32_t)aht20_data[1] << 12) |
                   ((uint32_t)aht20_data[2] << 4) |
                   ((uint32_t)aht20_data[3] >> 4);

    /* 拼接20位温度原始数据 ST[19:0]。 */
    temperature_raw = (((uint32_t)aht20_data[3] & 0x0F) << 16) |
                      ((uint32_t)aht20_data[4] << 8) |
                      (uint32_t)aht20_data[5];

    /* RH = SRH / 2^20 × 100%，结果保存为 0.1%RH。 */
    humidity_x10 =
        (uint16_t)((humidity_raw * 1000 + 524288) / 1048576);

    /* T = ST / 2^20 × 200 - 50，结果保存为 0.1℃。 */
    temperature_x10 =
        (int16_t)((int32_t)((temperature_raw * 2000 + 524288) / 1048576) - 500);

    /* 舍去超出 AHT20 输出范围的数据，不送入滤波器。 */
    if ((temperature_x10 < -500) || (temperature_x10 > 1500) ||
        (humidity_x10 > 1000))
        return 1;

    aht20_filter_add_sample(temperature_x10, humidity_x10);

    return 0;
}

/* 保留原阻塞式完整读取接口，供需要一次完成测量的代码使用。 */
uint8_t aht20_read_procedure(void)
{
    if (aht20_start_measurement() != 0)
        return 1;

    std_delayms(80);
    return aht20_read_measurement();
}

int16_t aht20_get_temperature_x10(void)
{
    return s_aht20_temperature_x10;
}

uint16_t aht20_get_humidity_x10(void)
{
    return s_aht20_humidity_x10;
}

/* 最终整数温度，四舍五入，不保留小数。 */
int16_t aht20_get_temperature(void)
{
    int16_t temperature;

    if (s_aht20_temperature_x10 >= 0)
        temperature = (s_aht20_temperature_x10 + 5) / 10;
    else
        temperature = (s_aht20_temperature_x10 - 5) / 10;

    return temperature + AHT20_TEMPERATURE_OFFSET;
}

/* 最终整数湿度，四舍五入并限制在0~100%RH。 */
uint8_t aht20_get_humidity(void)
{
    int16_t humidity = (int16_t)((s_aht20_humidity_x10 + 5) / 10);

    humidity += AHT20_HUMIDITY_OFFSET;
    if (humidity < 0)
        humidity = 0;
    if (humidity > 100)
        humidity = 100;

    return (uint8_t)humidity;
}

uint8_t aht20_filter_is_ready(void)
{
    return s_filter_ready;
}

