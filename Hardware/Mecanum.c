#include "Mecanum.h"
#include "Motor.h"
#include "Config.h"

/* ----------------------------------------------------------------------------
 * 四轮方向修正系数（集中定义，实车测试后只需把对应项改为 -1）
 * -------------------------------------------------------------------------- */
static const int8_t s_wheelDir[MOTOR_NUM] =
{
    WHEEL_DIR_M1,   /* 左前 */
    WHEEL_DIR_M2,   /* 右前 */
    WHEEL_DIR_M3,   /* 左后 */
    WHEEL_DIR_M4    /* 右后 */
};

/* ----------------------------------------------------------------------------
 * 内部函数：速度限幅到 -999 ~ 999
 * -------------------------------------------------------------------------- */
static int32_t Mecanum_Limit(int32_t v)
{
    if (v > SPEED_MAX)
    {
        return SPEED_MAX;
    }
    if (v < SPEED_MIN)
    {
        return SPEED_MIN;
    }
    return v;
}

/**
  * 函    数：麦轮控制初始化（内部调用电机初始化）
  * 参    数：无
  * 返 回 值：无
  */
void Mecanum_Init(void)
{
    Motor_Init();
}

/**
  * 函    数：麦轮运动解算并输出四轮速度
  * 参    数：vx     前后速度，前进为正
  *          vy     左右平移速度，向右为正
  *          omega  旋转速度，顺时针为正
  * 返 回 值：无
  *
  * 运动学公式（O 型安装，对角同型：左前/右后 A 轮，右前/左后 B 轮）：
  *   M1 左前 = vx + vy - omega
  *   M2 右前 = vx - vy + omega
  *   M3 左后 = vx - vy - omega
  *   M4 右后 = vx + vy + omega
  *
  * 注意：O 型与 X 型的区别仅在 vy（左右平移）这一项的符号相反。
  * 若实车测试发现平移方向反了，把下面四行里的 vy 符号整体取反即可。
  */
void Mecanum_Move(int16_t vx, int16_t vy, int16_t omega)
{
    int32_t w[MOTOR_NUM];

    /* 麦轮运动学解算（O 型） */
    w[MOTOR_M1] = vx + vy - omega;
    w[MOTOR_M2] = vx - vy + omega;
    w[MOTOR_M3] = vx - vy - omega;
    w[MOTOR_M4] = vx + vy + omega;

    /* 限幅 + 方向修正 + 输出 */
    for (uint8_t i = 0; i < MOTOR_NUM; i++)
    {
        w[i] = Mecanum_Limit(w[i]);
        Motor_SetSpeed(i, (int16_t)(w[i] * s_wheelDir[i]));
    }
}

/**
  * 函    数：麦轮停止（四轮全部停止）
  * 参    数：无
  * 返 回 值：无
  */
void Mecanum_Stop(void)
{
    Motor_Stop();
}
