#ifndef __BOARD_H
#define __BOARD_H

#include <stdint.h>

/* ----------------------------------------------------------------------------
 * 预留功能 IO：灯光、蜂鸣器
 * -------------------------------------------------------------------------- */
void Board_Init(void);                  /* 初始化灯光、蜂鸣器 */

void Board_LightOn(void);
void Board_LightOff(void);

void Board_BuzzerOn(void);
void Board_BuzzerOff(void);
void Board_BuzzerBeep(uint16_t ms);     /* 短鸣，用于档位切换等提示 */

#endif /* __BOARD_H */
