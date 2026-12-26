#include "stm32f10x.h"                  // Device header
#include "Motor.h"

/* ----------------------------------------------------------------------------
 * 四路电机的方向引脚查找表（与 Config.h 中的宏一一对应）
 * -------------------------------------------------------------------------- */
static GPIO_TypeDef *const s_in1Port[MOTOR_NUM] = {M1_IN1_GPIO, M2_IN1_GPIO, M3_IN1_GPIO, M4_IN1_GPIO};
static const uint16_t    s_in1Pin [MOTOR_NUM] = {M1_IN1_PIN,  M2_IN1_PIN,  M3_IN1_PIN,  M4_IN1_PIN };
static GPIO_TypeDef *const s_in2Port[MOTOR_NUM] = {M1_IN2_GPIO, M2_IN2_GPIO, M3_IN2_GPIO, M4_IN2_GPIO};
static const uint16_t    s_in2Pin [MOTOR_NUM] = {M1_IN2_PIN,  M2_IN2_PIN,  M3_IN2_PIN,  M4_IN2_PIN };

/* ----------------------------------------------------------------------------
 * 内部函数：设置某路电机的 IN1 / IN2 电平
 * -------------------------------------------------------------------------- */
static void Motor_SetDirection(uint8_t motor, uint8_t in1, uint8_t in2)
{
    if (in1) GPIO_SetBits  (s_in1Port[motor], s_in1Pin[motor]);
    else     GPIO_ResetBits(s_in1Port[motor], s_in1Pin[motor]);

    if (in2) GPIO_SetBits  (s_in2Port[motor], s_in2Pin[motor]);
    else     GPIO_ResetBits(s_in2Port[motor], s_in2Pin[motor]);
}

/* ----------------------------------------------------------------------------
 * 内部函数：设置某路电机的 PWM 比较值（占空比）
 * -------------------------------------------------------------------------- */
static void Motor_SetCompare(uint8_t motor, uint16_t compare)
{
    switch (motor)
    {
        case MOTOR_M1: TIM_SetCompare1(PWM_TIM2, compare); break; /* TIM2_CH1 */
        case MOTOR_M2: TIM_SetCompare2(PWM_TIM2, compare); break; /* TIM2_CH2 */
        case MOTOR_M3: TIM_SetCompare3(PWM_TIM3, compare); break; /* TIM3_CH3 */
        case MOTOR_M4: TIM_SetCompare4(PWM_TIM3, compare); break; /* TIM3_CH4 */
        default: break;
    }
}

/**
  * 函    数：电机驱动初始化（方向引脚、STBY、PWM 定时器）
  * 参    数：无
  * 返 回 值：无
  */
void Motor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;

    /* 1. 开启 GPIOA、GPIOB、AFIO、TIM2、TIM3 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2 | RCC_APB1Periph_TIM3, ENABLE);

    /* 2. 关闭 JTAG，保留 SWD，释放 PA15（STBY）作为普通 GPIO */
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    /* 3. 方向控制引脚 PA4~PA7、PB12~PB15 推挽输出，初始低电平 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = M1_IN1_PIN | M1_IN2_PIN | M2_IN1_PIN | M2_IN2_PIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, M1_IN1_PIN | M1_IN2_PIN | M2_IN1_PIN | M2_IN2_PIN);

    GPIO_InitStructure.GPIO_Pin = M3_IN1_PIN | M3_IN2_PIN | M4_IN1_PIN | M4_IN2_PIN;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOB, M3_IN1_PIN | M3_IN2_PIN | M4_IN1_PIN | M4_IN2_PIN);

    /* 4. STBY 引脚 PA15 推挽输出，初始低电平（待机，随后 Motor_Enable 拉高） */
    GPIO_InitStructure.GPIO_Pin = STBY_PIN;
    GPIO_Init(STBY_GPIO, &GPIO_InitStructure);
    GPIO_ResetBits(STBY_GPIO, STBY_PIN);

    /* 5. PWM 引脚 PA0、PA1、PB0、PB1 复用推挽输出 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin   = M1_PWM_PIN | M2_PWM_PIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin   = M3_PWM_PIN | M4_PWM_PIN;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 6. TIM2、TIM3 时基单元（向上计数） */
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.TIM_Prescaler         = PWM_PSC;
    TIM_TimeBaseStructure.TIM_Period            = PWM_ARR;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(PWM_TIM2, &TIM_TimeBaseStructure);
    TIM_TimeBaseInit(PWM_TIM3, &TIM_TimeBaseStructure);

    /* 7. PWM 输出比较通道：PWM1 模式，初始占空比 0 */
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_Pulse       = 0;

    TIM_OC1Init(PWM_TIM2, &TIM_OCInitStructure);    /* M1: TIM2_CH1 */
    TIM_OC2Init(PWM_TIM2, &TIM_OCInitStructure);    /* M2: TIM2_CH2 */
    TIM_OC3Init(PWM_TIM3, &TIM_OCInitStructure);    /* M3: TIM3_CH3 */
    TIM_OC4Init(PWM_TIM3, &TIM_OCInitStructure);    /* M4: TIM3_CH4 */

    /* 8. 开启预装载，保证占空比更新稳定 */
    TIM_OC1PreloadConfig(PWM_TIM2, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(PWM_TIM2, TIM_OCPreload_Enable);
    TIM_OC3PreloadConfig(PWM_TIM3, TIM_OCPreload_Enable);
    TIM_OC4PreloadConfig(PWM_TIM3, TIM_OCPreload_Enable);

    /* 9. 启动定时器 */
    TIM_Cmd(PWM_TIM2, ENABLE);
    TIM_Cmd(PWM_TIM3, ENABLE);

    /* 10. STBY 拉高，使能 TB6612 */
    Motor_Enable();
}

/**
  * 函    数：使能 TB6612（STBY 拉高）
  * 参    数：无
  * 返 回 值：无
  */
void Motor_Enable(void)
{
    GPIO_SetBits(STBY_GPIO, STBY_PIN);
}

/**
  * 函    数：设置单路电机速度
  * 参    数：motor  电机编号，0~3 对应 M1~M4
  *          speed  速度，范围 -999~999，正数正转、负数反转、0 停止
  * 返 回 值：无
  */
void Motor_SetSpeed(uint8_t motor, int16_t speed)
{
    if (motor >= MOTOR_NUM)
    {
        return;
    }

    /* 速度限幅 */
    if (speed > SPEED_MAX)
    {
        speed = SPEED_MAX;
    }
    if (speed < SPEED_MIN)
    {
        speed = SPEED_MIN;
    }

    if (speed > 0)
    {
        /* 正转：IN1 高、IN2 低 */
        Motor_SetDirection(motor, 1, 0);
        Motor_SetCompare(motor, (uint16_t)speed);
    }
    else if (speed < 0)
    {
        /* 反转：IN1 低、IN2 高 */
        Motor_SetDirection(motor, 0, 1);
        Motor_SetCompare(motor, (uint16_t)(-speed));
    }
    else
    {
        /* 停止/滑行：IN1、IN2 均低 */
        Motor_SetDirection(motor, 0, 0);
        Motor_SetCompare(motor, 0);
    }
}

/**
  * 函    数：四路电机全部停止
  * 参    数：无
  * 返 回 值：无
  */
void Motor_Stop(void)
{
    Motor_SetSpeed(MOTOR_M1, 0);
    Motor_SetSpeed(MOTOR_M2, 0);
    Motor_SetSpeed(MOTOR_M3, 0);
    Motor_SetSpeed(MOTOR_M4, 0);
}
