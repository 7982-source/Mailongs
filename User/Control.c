#include <stdint.h>
#include "Control.h"
#include "Config.h"
#include "PS2.h"
#include "Mecanum.h"
#include "Serial.h"
#include "Board.h"

/* ----------------------------------------------------------------------------
 * 运行模式
 * -------------------------------------------------------------------------- */
#define CONTROL_MODE_PS2    0           /* PS2 手动（默认） */
#define CONTROL_MODE_ESP32  1           /* ESP32 遥控 */

/* PS2 原始数据调试打印：1 打开（每个循环打印、并屏蔽状态帧，方便观察），0 关闭 */
#define PS2_DEBUG           1

/* ----------------------------------------------------------------------------
 * 状态变量
 * -------------------------------------------------------------------------- */
static uint8_t  s_gear        = 0;              /* 当前档位 0 低 / 1 中 / 2 高 */
static uint8_t  s_selectLast  = 0;              /* SELECT 上一轮电平，用于按下沿检测 */
static uint8_t  s_mode        = CONTROL_MODE_PS2;  /* 运行模式 */
static int16_t  s_espVx       = 0;              /* ESP32 运动命令：前后 */
static int16_t  s_espVy       = 0;              /* ESP32 运动命令：平移 */
static int16_t  s_espOmega    = 0;              /* ESP32 运动命令：旋转 */
static uint16_t s_dbgCnt      = 0;              /* PS2 调试打印计数 */

/* 三档速度对应的最大 PWM */
static const uint16_t s_gearMax[GEAR_NUM] = { GEAR_SPEED_0, GEAR_SPEED_1, GEAR_SPEED_2 };

/* ----------------------------------------------------------------------------
 * 内部函数：摇杆值映射
 *   raw  减去中点后的摇杆值，约 -127 ~ 128
 *   max  当前档位对应的最大 PWM
 * 处理：死区内归零，死区外按剩余有效行程线性映射到 ±max，并限幅。
 * -------------------------------------------------------------------------- */
static int16_t Control_MapAxis(int16_t raw, int16_t max)
{
    int32_t out = 0;
    int16_t range = STICK_CENTER - STICK_DEADZONE;  /* 单侧有效行程 */

    if (raw > STICK_DEADZONE)
    {
        out = (int32_t)(raw - STICK_DEADZONE) * max / range;
    }
    else if (raw < -STICK_DEADZONE)
    {
        out = (int32_t)(raw + STICK_DEADZONE) * max / range;
    }

    if (out > SPEED_MAX)
    {
        out = SPEED_MAX;
    }
    if (out < SPEED_MIN)
    {
        out = SPEED_MIN;
    }
    return (int16_t)out;
}

/* ----------------------------------------------------------------------------
 * 内部函数：简单字符串比较（避免引入 string.h）
 * -------------------------------------------------------------------------- */
static uint8_t Control_StrEqual(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (*a != *b)
        {
            return 0;
        }
        a++;
        b++;
    }
    return (*a == *b) ? 1 : 0;
}

/* ----------------------------------------------------------------------------
 * 内部函数：字符串转有符号整数（atoi 简化版，不校验非法字符）
 * -------------------------------------------------------------------------- */
static int32_t Control_Atoi(const char *s)
{
    int32_t num = 0;
    int8_t sign = 1;

    if (*s == '-')
    {
        sign = -1;
        s++;
    }
    else if (*s == '+')
    {
        s++;
    }

    while (*s >= '0' && *s <= '9')
    {
        num = num * 10 + (*s - '0');
        s++;
    }
    return sign * num;
}

/* ----------------------------------------------------------------------------
 * 内部函数：按逗号切分命令行（原地把逗号替换为 '\0'），返回字段个数
 * -------------------------------------------------------------------------- */
static uint8_t Control_Split(char *line, char *argv[], uint8_t maxArg)
{
    uint8_t argc = 0;

    if (line == 0 || *line == '\0')
    {
        return 0;
    }

    argv[argc++] = line;
    while (*line && argc < maxArg)
    {
        if (*line == ',')
        {
            *line = '\0';
            argv[argc++] = line + 1;
        }
        line++;
    }
    return argc;
}

/* ----------------------------------------------------------------------------
 * 内部函数：速度限幅到 -999 ~ 999
 * -------------------------------------------------------------------------- */
static int16_t Control_Clamp(int32_t v)
{
    if (v > SPEED_MAX)
    {
        return SPEED_MAX;
    }
    if (v < SPEED_MIN)
    {
        return SPEED_MIN;
    }
    return (int16_t)v;
}

/* ----------------------------------------------------------------------------
 * 内部函数：处理 ESP32-CAM 下发的控制命令
 * 协议见 Serial.h 头部说明。
 * -------------------------------------------------------------------------- */
static void Control_HandleEsp32Cmd(char *line)
{
    char *argv[6];
    uint8_t argc = Control_Split(line, argv, 6);

    if (argc == 0)
    {
        return;
    }

    if (Control_StrEqual(argv[0], "STOP"))
    {
        /* 停车，任何模式有效 */
        Mecanum_Stop();
        s_espVx = 0;
        s_espVy = 0;
        s_espOmega = 0;
    }
    else if (Control_StrEqual(argv[0], "MV"))
    {
        /* 麦轮运动：仅在 ESP32 遥控模式下生效，此处先存起来 */
        if (argc >= 4)
        {
            s_espVx    = Control_Clamp(Control_Atoi(argv[1]));
            s_espVy    = Control_Clamp(Control_Atoi(argv[2]));
            s_espOmega = Control_Clamp(Control_Atoi(argv[3]));
        }
    }
    else if (Control_StrEqual(argv[0], "GEAR"))
    {
        /* 设置速度档位 0/1/2 */
        if (argc >= 2)
        {
            int32_t g = Control_Atoi(argv[1]);
            if (g >= 0 && g < GEAR_NUM)
            {
                s_gear = (uint8_t)g;
            }
        }
    }
    else if (Control_StrEqual(argv[0], "LIGHT"))
    {
        /* 灯光 0 关 / 1 开 */
        if (argc >= 2)
        {
            if (Control_Atoi(argv[1]) != 0)
            {
                Board_LightOn();
            }
            else
            {
                Board_LightOff();
            }
        }
    }
    else if (Control_StrEqual(argv[0], "BUZZ"))
    {
        /* 蜂鸣器鸣叫，1~1000ms（阻塞式实现） */
        if (argc >= 2)
        {
            int32_t ms = Control_Atoi(argv[1]);
            if (ms < 1)
            {
                ms = 1;
            }
            if (ms > 1000)
            {
                ms = 1000;
            }
            Board_BuzzerBeep((uint16_t)ms);
        }
    }
    else if (Control_StrEqual(argv[0], "MODE"))
    {
        /* 运行模式 0 PS2 手动 / 1 ESP32 遥控 */
        if (argc >= 2)
        {
            if (Control_Atoi(argv[1]) == 1)
            {
                s_mode = CONTROL_MODE_ESP32;
            }
            else
            {
                s_mode = CONTROL_MODE_PS2;
            }
        }
    }
    /* 未知命令：忽略 */
}

/**
  * 函    数：控制逻辑初始化
  * 参    数：无
  * 返 回 值：无
  */
void Control_Init(void)
{
    s_gear       = 0;
    s_selectLast = 0;
    s_mode       = CONTROL_MODE_PS2;
    s_espVx      = 0;
    s_espVy      = 0;
    s_espOmega   = 0;
}

/**
  * 函    数：主循环控制逻辑（每次调用约 10ms 周期）
  * 参    数：无
  * 返 回 值：无
  */
void Control_Update(void)
{
    char cmd[48];                       /* ESP32 命令行缓冲 */
    PS2_Data ps2;
    uint8_t select;
    int16_t vx, vy, omega;
    int16_t gearMax;

    /* 1. 处理 ESP32 下发的控制命令（任何模式都接收） */
    while (Serial_ReadLine(cmd, sizeof(cmd)))
    {
        Control_HandleEsp32Cmd(cmd);
    }

    /* 2. ESP32 遥控模式：运动由最近一次 MV 命令决定，不读取 PS2 */
    if (s_mode == CONTROL_MODE_ESP32)
    {
        Mecanum_Move(s_espVx, s_espVy, s_espOmega);
        /* ESP32 模式下控制源为 ESP32，link 恒为 1 */
        Serial_SendStatus(s_gear, s_espVx, s_espVy, s_espOmega, 1, s_mode);
        return;
    }

    /* 3. PS2 手动模式：读取 PS2，失败则立即停车并上报失联 */
    if (!PS2_Read(&ps2))
    {
        Mecanum_Stop();                                 /* 不允许保留上次速度 */
        Serial_SendStatus(s_gear, 0, 0, 0, 0, s_mode);  /* link=0 */
        return;
    }

    /* 4. SELECT 按下沿检测，循环切换速度档位（数字/模拟模式都有效） */
    select = ((ps2.key1 & PS2_KEY_SELECT) == 0) ? 1 : 0;    /* 低电平按下 */
    if (select && !s_selectLast)
    {
        s_gear = (s_gear + 1) % GEAR_NUM;
        Board_BuzzerBeep(50);                           /* 可选：切换短鸣提示 */
    }
    s_selectLast = select;
    gearMax = (int16_t)s_gearMax[s_gear];

#if PS2_DEBUG
    /* 调试：每 2 秒打印 3 条（避免刷屏），id：115=模拟红灯，65=数字绿灯 */
    s_dbgCnt++;
    if (s_dbgCnt % 200 < 3)
    {
        Serial_SendString("PS2 id=");
        Serial_SendNum(ps2.id);
        Serial_SendString(" lx="); Serial_SendNum(ps2.lx);
        Serial_SendString(" ly="); Serial_SendNum(ps2.ly);
        Serial_SendString(" rx="); Serial_SendNum(ps2.rx);
        Serial_SendString(" ry="); Serial_SendNum(ps2.ry);
        Serial_SendString("\r\n");
    }
#endif

    /* 数字模式（绿灯）：摇杆数据无效，禁止运动，防止上电乱转 */
    if (ps2.id != PS2_MODE_ANALOG)
    {
        Mecanum_Move(0, 0, 0);
        Serial_SendStatus(s_gear, 0, 0, 0, 1, s_mode);
        return;
    }

    /* 5. 摇杆 -> vx / vy / omega（死区 + 映射到当前档位最大 PWM）
     *    左摇杆上下 = 前后：向上数值变小，故 vx = 128 - ly（前进为正）
     *    左摇杆左右 = 平移：向右数值变大，vy = lx - 128（向右为正）
     *    右摇杆左右 = 旋转：向右数值变大，omega = rx - 128（顺时针为正）
     *    若实车方向相反，在下面三行修正符号即可。
     */
    vx    = Control_MapAxis((int16_t)(STICK_CENTER - ps2.ly), gearMax);
    vy    = Control_MapAxis((int16_t)(ps2.lx - STICK_CENTER),  gearMax);
    omega = Control_MapAxis((int16_t)(ps2.rx - STICK_CENTER),  gearMax);
    /* ps2.ry 预留，暂不使用 */

    /* 6. 麦轮运动学解算并输出 */
    Mecanum_Move(vx, vy, omega);

    /* 7. 通过 USART1 向 ESP32-CAM 上报状态（调试模式不发送，避免刷屏） */
#if !PS2_DEBUG
    Serial_SendStatus(s_gear, vx, vy, omega, 1, s_mode);
#endif
}
