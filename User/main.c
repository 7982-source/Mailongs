#include "Delay.h"
#include "Mecanum.h"
#include "PS2.h"
#include "Serial.h"
#include "I2C.h"
#include "Board.h"
#include "Control.h"
#include "Config.h"
/**
  * 函    数：主函数
  * 参    数：无
  * 返 回 值：int
  *
  * 初始化顺序按需求文档第 5 节执行，随后进入 10ms 周期主循环。
  */
int main(void)
{
    /* 电机 + PWM + STBY（内部关闭 JTAG、保留 SWD） */
    Mecanum_Init();

    /* PS2 手柄接收器 */
    PS2_Init();

    /* USART1，与 ESP32-CAM 通信 */
    Serial_Init();

    /* I2C2，OLED/IMU/EEPROM 预留总线 */
    I2C2_Init();

    /* 预留 IO：灯光、蜂鸣器、备用按键 */
    Board_Init();

    /* 控制逻辑状态初始化 */
    Control_Init();

    while (1)
    {
        /* 读 PS2 + 档位切换 + 摇杆解算 + 麦轮输出 + 串口上报 */
        Control_Update();

        /* 约 10ms 一个周期 */
        Delay_ms(10);
    }
}
