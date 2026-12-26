#ifndef __CONTROL_H
#define __CONTROL_H

/* ----------------------------------------------------------------------------
 * 控制逻辑：PS2 读取、SELECT 档位切换、摇杆映射、失联停车、状态上报
 *
 * Control_Update 应在主循环中周期调用（约每 10 ms 一次）。
 * -------------------------------------------------------------------------- */
void Control_Init(void);
void Control_Update(void);

#endif /* __CONTROL_H */
