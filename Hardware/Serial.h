#ifndef __SERIAL_H
#define __SERIAL_H

#include <stdint.h>

/* ============================================================================
 * STM32 <-> ESP32-CAM 串口协议（USART1，115200 8N1）
 *
 * 均为 ASCII 文本，逗号分隔，'\n' 结尾（容忍 '\r'）。
 *
 * 【上行】STM32 -> ESP32（每 10ms 上报一次）：
 *   D,<gear>,<vx>,<vy>,<omega>,<link>,<mode>\r\n
 *     gear  速度档位，0 低速 / 1 中速 / 2 高速
 *     vx    前后速度，vy 左右平移速度，omega 旋转速度，范围 -999~999
 *     link  控制源连接状态：PS2 模式=PS2 连接(1/0)，ESP32 模式恒为 1
 *     mode  运行模式，0 PS2 手动 / 1 ESP32 遥控
 *
 * 【下行】ESP32 -> STM32（一行一条命令，命令名 + 可选逗号参数）：
 *     STOP                  立即停车（任何模式有效）
 *     MV,<vx>,<vy>,<omega>  麦轮运动（仅 ESP32 遥控模式生效，-999~999）
 *     GEAR,<g>              设置速度档位 0/1/2
 *     LIGHT,<s>             灯光 0 关 / 1 开
 *     BUZZ,<ms>             蜂鸣器鸣叫毫秒数（1~1000）
 *     MODE,<m>              运行模式 0 PS2 手动(默认) / 1 ESP32 遥控
 *
 * 模式说明：
 *     MODE 0（PS2 手动，默认）：运动由 PS2 摇杆决定，MV 命令忽略；PS2 失联停车。
 *     MODE 1（ESP32 遥控）：运动由最近一次 MV 命令决定，不再读取 PS2。
 *     STOP / GEAR / LIGHT / BUZZ / MODE 在两种模式下均生效。
 * ============================================================================ */

void Serial_Init(void);
void Serial_SendChar(char ch);
void Serial_SendString(const char *str);
void Serial_SendNum(int32_t num);
void Serial_SendStatus(uint8_t gear, int16_t vx, int16_t vy, int16_t omega,
                       uint8_t link, uint8_t mode);

uint8_t Serial_RxAvailable(void);               /* 接收缓冲是否有字节 */
uint8_t Serial_ReadByte(void);                  /* 从缓冲读一个字节（无数据返回 0） */
uint8_t Serial_ReadLine(char *buf, uint8_t maxLen); /* 读取一行（去 \r\n），1=得到完整一行 */

#endif /* __SERIAL_H */
