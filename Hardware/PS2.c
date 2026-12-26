#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "PS2.h"
#include "Config.h"

/* ----------------------------------------------------------------------------
 * 引脚读写宏（提升可读性）
 * -------------------------------------------------------------------------- */
#define PS2_CMD_HIGH()  GPIO_SetBits(PS2_CMD_GPIO, PS2_CMD_PIN)
#define PS2_CMD_LOW()   GPIO_ResetBits(PS2_CMD_GPIO, PS2_CMD_PIN)
#define PS2_ATT_HIGH()  GPIO_SetBits(PS2_ATT_GPIO, PS2_ATT_PIN)
#define PS2_ATT_LOW()   GPIO_ResetBits(PS2_ATT_GPIO, PS2_ATT_PIN)
#define PS2_CLK_HIGH()  GPIO_SetBits(PS2_CLK_GPIO, PS2_CLK_PIN)
#define PS2_CLK_LOW()   GPIO_ResetBits(PS2_CLK_GPIO, PS2_CLK_PIN)
#define PS2_DAT_READ()  GPIO_ReadInputDataBit(PS2_DAT_GPIO, PS2_DAT_PIN)

/* ----------------------------------------------------------------------------
 * 内部函数：通过模拟 SPI 时序读写一个字节（LSB 先）
 *
 * 时序对齐众灵 PS2 接收器：每个 bit 走「CLK 高 -> 低 -> 高」，
 * 在第二个高电平读取 DAT（此接收器回包整体延迟一个字节）。
 * -------------------------------------------------------------------------- */
static uint8_t PS2_ExchangeByte(uint8_t cmd)
{
    uint8_t i;
    uint8_t recv = 0;

    for (i = 0; i < 8; i++)
    {
        /* 输出当前 CMD 位（LSB 先） */
        if (cmd & 0x01) PS2_CMD_HIGH();
        else            PS2_CMD_LOW();
        cmd >>= 1;

        PS2_CLK_HIGH();
        Delay_us(5);
        PS2_CLK_LOW();
        Delay_us(5);
        PS2_CLK_HIGH();
        if (PS2_DAT_READ()) recv |= (uint8_t)(1 << i);
    }

    PS2_CMD_HIGH();                     /* 释放 CMD */
    return recv;
}

/**
  * 函    数：PS2 接收器初始化（仅初始化 IO，接收器上电后自动进入模拟模式）
  * 参    数：无
  * 返 回 值：无
  */
void PS2_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* DAT：上拉输入 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin   = PS2_DAT_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(PS2_DAT_GPIO, &GPIO_InitStructure);

    /* CMD / ATT / CLK：推挽输出，初始高电平 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin   = PS2_CMD_PIN | PS2_ATT_PIN | PS2_CLK_PIN;
    GPIO_Init(PS2_CMD_GPIO, &GPIO_InitStructure);
    PS2_CMD_HIGH();
    PS2_ATT_HIGH();
    PS2_CLK_HIGH();

    /* 上电后等待接收器稳定 */
    Delay_ms(100);
}

/**
  * 函    数：读取一次完整手柄数据（9 字节）
  * 参    数：data  输出结构体，保存按键与摇杆值
  * 返 回 值：1 通信成功，0 通信失败
  *
  * 众灵接收器数据布局（回包整体延迟一个字节）：
  *   buf[1] = 模式（0x41 数字 / 0x73 模拟）
  *   buf[2] = 0x5A 确认
  *   buf[3] = 按键组1，buf[4] = 按键组2
  *   buf[5..8] = 右摇杆 X/Y、左摇杆 X/Y
  */
uint8_t PS2_Read(PS2_Data *data)
{
    uint8_t buf[9];
    uint8_t i;

    PS2_ATT_LOW();
    buf[0] = PS2_ExchangeByte(0x01);            /* 启动命令 */
    buf[1] = PS2_ExchangeByte(0x42);            /* 请求数据（返回模式） */
    for (i = 2; i < 9; i++)
    {
        buf[i] = PS2_ExchangeByte(buf[0]);      /* 后续字节送首字节回显 */
    }
    PS2_ATT_HIGH();

    /* 校验模式字节 */
    if (buf[1] != PS2_MODE_DIGITAL && buf[1] != PS2_MODE_ANALOG)
    {
        return 0;
    }

    data->id   = buf[1];
    data->key1 = buf[3];
    data->key2 = buf[4];
    data->rx   = buf[5];
    data->ry   = buf[6];
    data->lx   = buf[7];
    data->ly   = buf[8];

    return 1;
}
