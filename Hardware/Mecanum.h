#ifndef __MECANUM_H
#define __MECANUM_H

#include <stdint.h>

/* ----------------------------------------------------------------------------
 * 麦轮运动控制接口
 *
 * vx     前后速度，前进为正，范围约 -999~999
 * vy     左右平移速度，向右为正
 * omega  旋转速度，顺时针为正
 * -------------------------------------------------------------------------- */
void Mecanum_Init(void);
void Mecanum_Move(int16_t vx, int16_t vy, int16_t omega);
void Mecanum_Stop(void);

#endif /* __MECANUM_H */
