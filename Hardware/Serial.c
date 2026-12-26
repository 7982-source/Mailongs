#include "stm32f10x.h"                  // Device header
#include "Serial.h"
#include "Config.h"

/* ----------------------------------------------------------------------------
 * 接收环形缓冲（单生产者 = USART1 中断，单消费者 = 主循环）
 * -------------------------------------------------------------------------- */
#define SERIAL_RX_BUF_SIZE  64          /* 环形缓冲容量 */
#define SERIAL_LINE_MAX     48          /* 单行命令最大长度 */

static volatile uint8_t s_rxBuf[SERIAL_RX_BUF_SIZE];
static volatile uint8_t s_rxHead = 0;   /* 中断写指针 */
static volatile uint8_t s_rxTail = 0;   /* 主循环读指针 */

/* 行缓冲：跨多次读取累积一条命令行 */
static char    s_lineBuf[SERIAL_LINE_MAX];
static uint8_t s_lineLen = 0;

/**
  * 函    数：USART1 中断服务函数（接收 ESP32 数据到环形缓冲）
  * 参    数：无
  * 返 回 值：无
  */
void USART1_IRQHandler(void)
{
    /* 接收寄存器非空 */
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART1);
        uint8_t next = (uint8_t)((s_rxHead + 1) % SERIAL_RX_BUF_SIZE);

        if (next != s_rxTail)           /* 未满才写入，满则丢弃 */
        {
            s_rxBuf[s_rxHead] = ch;
            s_rxHead = next;
        }
    }

    /* 溢出错误：读一次数据清除 ORE 标志，避免中断卡死 */
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET)
    {
        (void)USART_ReceiveData(USART1);
    }
}

/**
  * 函    数：USART1 初始化（与 ESP32-CAM 通信，115200 8N1，中断接收）
  * 参    数：无
  * 返 回 值：无
  */
void Serial_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 使能 GPIOA、USART1 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    /* TX：PA9 复用推挽输出 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin   = USART1_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART1_TX_GPIO, &GPIO_InitStructure);

    /* RX：PA10 上拉输入 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin   = USART1_RX_PIN;
    GPIO_Init(USART1_RX_GPIO, &GPIO_InitStructure);

    /* USART 参数：115200 8N1 */
    USART_InitStructure.USART_BaudRate            = USART1_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* 使能接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    /* 配置 USART1 中断优先级 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

/**
  * 函    数：发送一个字节
  * 参    数：ch  要发送的字符
  * 返 回 值：无
  */
void Serial_SendChar(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    USART_SendData(USART1, (uint8_t)ch);
}

/**
  * 函    数：发送字符串
  * 参    数：str  以 '\0' 结尾的字符串
  * 返 回 值：无
  */
void Serial_SendString(const char *str)
{
    while (*str)
    {
        Serial_SendChar(*str++);
    }
}

/**
  * 函    数：发送有符号十进制整数
  * 参    数：num  要发送的整数
  * 返 回 值：无
  */
void Serial_SendNum(int32_t num)
{
    char buf[12];
    uint8_t i = 0;

    if (num < 0)
    {
        Serial_SendChar('-');
        num = -num;
    }
    else if (num == 0)
    {
        Serial_SendChar('0');
        return;
    }

    /* 逆序取出十进制位 */
    while (num > 0)
    {
        buf[i++] = (char)('0' + (num % 10));
        num /= 10;
    }

    while (i > 0)
    {
        Serial_SendChar(buf[--i]);
    }
}

/**
  * 函    数：向 ESP32-CAM 上报一帧状态
  * 参    数：gear  速度档位 0~2
  *          vx, vy, omega  当前运动速度
  *          link  PS2 连接状态 1/0
  *          mode  运行模式 0 PS2 手动 / 1 ESP32 遥控
  * 返 回 值：无
  *
  * 帧格式：D,<gear>,<vx>,<vy>,<omega>,<link>,<mode>\r\n
  */
void Serial_SendStatus(uint8_t gear, int16_t vx, int16_t vy, int16_t omega,
                       uint8_t link, uint8_t mode)
{
    Serial_SendChar('D');
    Serial_SendChar(',');
    Serial_SendNum(gear);
    Serial_SendChar(',');
    Serial_SendNum(vx);
    Serial_SendChar(',');
    Serial_SendNum(vy);
    Serial_SendChar(',');
    Serial_SendNum(omega);
    Serial_SendChar(',');
    Serial_SendNum(link);
    Serial_SendChar(',');
    Serial_SendNum(mode);
    Serial_SendString("\r\n");
}

/**
  * 函    数：查询接收缓冲是否有字节
  * 参    数：无
  * 返 回 值：1 有数据，0 无数据
  */
uint8_t Serial_RxAvailable(void)
{
    return (s_rxHead != s_rxTail) ? 1 : 0;
}

/**
  * 函    数：从接收缓冲读取一个字节（非阻塞）
  * 参    数：无
  * 返 回 值：读取到的字节；无数据时返回 0
  */
uint8_t Serial_ReadByte(void)
{
    uint8_t ch = 0;
    if (s_rxHead != s_rxTail)
    {
        ch = s_rxBuf[s_rxTail];
        s_rxTail = (uint8_t)((s_rxTail + 1) % SERIAL_RX_BUF_SIZE);
    }
    return ch;
}

/**
  * 函    数：读取一行命令（以 '\n' 结尾，自动去掉 '\r'）
  * 参    数：buf     输出缓冲区
  *          maxLen  缓冲区长度
  * 返 回 值：1 得到完整一行，0 尚无完整行
  *
  * 说明：跨多次调用累积不完整的行，直到收到 '\n' 才返回。
  */
uint8_t Serial_ReadLine(char *buf, uint8_t maxLen)
{
    while (Serial_RxAvailable())
    {
        uint8_t ch = Serial_ReadByte();

        if (ch == '\n')
        {
            uint8_t i;
            for (i = 0; i < s_lineLen && i < maxLen - 1; i++)
            {
                buf[i] = s_lineBuf[i];
            }
            buf[i] = '\0';
            s_lineLen = 0;
            return 1;
        }
        if (ch == '\r')
        {
            continue;
        }
        if (s_lineLen < SERIAL_LINE_MAX - 1)
        {
            s_lineBuf[s_lineLen++] = (char)ch;
        }
        /* 超出行长则丢弃该字节 */
    }
    return 0;
}
