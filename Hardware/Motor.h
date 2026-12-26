#ifndef __MOTOR_H
#define __MOTOR_H

#include <stdint.h>
#include "Config.h"

/* ----------------------------------------------------------------------------
 * 电机驱动接口（TB6612 四路电机）
 * -------------------------------------------------------------------------- */
void Motor_Init(void);                                  /* 初始化方向引脚、STBY、PWM */
void Motor_Enable(void);                                /* STBY 拉高，使能驱动芯片 */
void Motor_SetSpeed(uint8_t motor, int16_t speed);      /* 设置单路电机速度 -999~999 */
void Motor_Stop(void);                                  /* 四路电机全部停止 */

#endif /* __MOTOR_H */
