#ifndef __CONFIG_H
#define __CONFIG_H

/* ============================================================================
 * 麦轮小车底盘配置 —— 引脚定义与参数集中配置
 *
 * 本文件集中管理底盘相关的所有引脚与参数，实车调试时只需修改本文件，
 * 不需要改动 Motor.c / Mecanum.c 中的逻辑。
 * ============================================================================ */

/* ----------------------------------------------------------------------------
 * 一、电机编号定义（motor 参数取值 0~3，对应 M1~M4）
 * -------------------------------------------------------------------------- */
#define MOTOR_M1        0           /* 左前轮，A 轮 */
#define MOTOR_M2        1           /* 右前轮，B 轮 */
#define MOTOR_M3        2           /* 左后轮，B 轮 */
#define MOTOR_M4        3           /* 右后轮，A 轮 */
#define MOTOR_NUM       4           /* 电机总数 */

/* ----------------------------------------------------------------------------
 * 二、电机 PWM 引脚（复用推挽输出）
 * -------------------------------------------------------------------------- */
#define M1_PWM_GPIO     GPIOA
#define M1_PWM_PIN      GPIO_Pin_0  /* TIM2_CH1 */
#define M2_PWM_GPIO     GPIOA
#define M2_PWM_PIN      GPIO_Pin_1  /* TIM2_CH2 */
#define M3_PWM_GPIO     GPIOB
#define M3_PWM_PIN      GPIO_Pin_0  /* TIM3_CH3 */
#define M4_PWM_GPIO     GPIOB
#define M4_PWM_PIN      GPIO_Pin_1  /* TIM3_CH4 */

/* ----------------------------------------------------------------------------
 * 三、电机方向控制引脚 IN1 / IN2（通用推挽输出）
 *
 * 方向逻辑：IN1 高、IN2 低 -> 正转；IN1 低、IN2 高 -> 反转；
 *           IN1/IN2 均低 -> 停止/滑行；禁止 IN1/IN2 同时为高。
 * -------------------------------------------------------------------------- */
#define M1_IN1_GPIO     GPIOA
#define M1_IN1_PIN      GPIO_Pin_4
#define M1_IN2_GPIO     GPIOA
#define M1_IN2_PIN      GPIO_Pin_5

#define M2_IN1_GPIO     GPIOA
#define M2_IN1_PIN      GPIO_Pin_6
#define M2_IN2_GPIO     GPIOA
#define M2_IN2_PIN      GPIO_Pin_7

#define M3_IN1_GPIO     GPIOB
#define M3_IN1_PIN      GPIO_Pin_12
#define M3_IN2_GPIO     GPIOB
#define M3_IN2_PIN      GPIO_Pin_13

#define M4_IN1_GPIO     GPIOB
#define M4_IN1_PIN      GPIO_Pin_14
#define M4_IN2_GPIO     GPIOB
#define M4_IN2_PIN      GPIO_Pin_15

/* ----------------------------------------------------------------------------
 * 四、TB6612 使能 STBY
 * -------------------------------------------------------------------------- */
#define STBY_GPIO       GPIOA
#define STBY_PIN        GPIO_Pin_15  /* PA15 默认 JTAG-JTDI，需关闭 JTAG 保留 SWD */

/* ----------------------------------------------------------------------------
 * 五、PWM 参数
 *
 * 定时器时钟：TIM2/TIM3 挂 APB1。系统时钟 72MHz、APB1 预分频 2 时，
 * 定时器时钟为 72MHz。
 * PWM 频率 = 72MHz / ((PWM_PSC+1) * (PWM_ARR+1))
 *          = 72MHz / (7 * 1000) ≈ 10.29 kHz（约 10 kHz）
 * -------------------------------------------------------------------------- */
#define PWM_TIM2        TIM2
#define PWM_TIM3        TIM3
#define PWM_PSC         (7 - 1)     /* 预分频寄存器值，实际分频系数为 7 */
#define PWM_ARR         999         /* 自动重装载值，比较范围 0 ~ 999 */

/* ----------------------------------------------------------------------------
 * 六、速度限幅（PWM 比较值范围）
 * -------------------------------------------------------------------------- */
#define SPEED_MAX       999
#define SPEED_MIN       (-999)

/* ----------------------------------------------------------------------------
 * 七、四轮方向修正系数（实车测试后修改）
 *
 * 麦轮为 O 型安装（运动学公式见 Mecanum.c，已按 O 型处理 vy 符号）。
 * 实测：M1/M2 给正速度前进、M3/M4 给正速度后退，故后轮 M3/M4 反向。
 * -------------------------------------------------------------------------- */
#define WHEEL_DIR_M1    1
#define WHEEL_DIR_M2    1
#define WHEEL_DIR_M3    (-1)
#define WHEEL_DIR_M4    (-1)

/* ----------------------------------------------------------------------------
 * 八、PS2 手柄接收器引脚（模拟 SPI 时序）
 *
 * 注意：DAT 由 5V 供电的接收器回传，可能为 5V 电平，STM32F103 引脚不耐 5V，
 *       硬件上必须加电平转换/限流保护，并保证两侧共地。
 * -------------------------------------------------------------------------- */
#define PS2_DAT_GPIO    GPIOB
#define PS2_DAT_PIN     GPIO_Pin_5   /* DAT，上拉输入，接收器 -> STM32 */
#define PS2_CMD_GPIO    GPIOB
#define PS2_CMD_PIN     GPIO_Pin_9   /* CMD，推挽输出，STM32 -> 接收器 */
#define PS2_ATT_GPIO    GPIOB
#define PS2_ATT_PIN     GPIO_Pin_8   /* ATT/CS，推挽输出，低电平选中 */
#define PS2_CLK_GPIO    GPIOB
#define PS2_CLK_PIN     GPIO_Pin_7   /* CLK，推挽输出 */

/* ----------------------------------------------------------------------------
 * 九、USART1（与 ESP32-CAM 通信）
 * -------------------------------------------------------------------------- */
#define USART1_TX_GPIO  GPIOA
#define USART1_TX_PIN   GPIO_Pin_9   /* 复用推挽输出 -> ESP32 RX */
#define USART1_RX_GPIO  GPIOA
#define USART1_RX_PIN   GPIO_Pin_10  /* 浮空/上拉输入 <- ESP32 TX */
#define USART1_BAUDRATE 115200

/* ----------------------------------------------------------------------------
 * 十、I2C2（OLED、IMU、EEPROM 等扩展设备）
 * -------------------------------------------------------------------------- */
#define I2C2_SCL_GPIO   GPIOB
#define I2C2_SCL_PIN    GPIO_Pin_10  /* 复用开漏输出，建议外接 4.7k 上拉 */
#define I2C2_SDA_GPIO   GPIOB
#define I2C2_SDA_PIN    GPIO_Pin_11  /* 复用开漏输出，建议外接 4.7k 上拉 */
#define I2C2_CLOCK_SPEED 100000      /* 100 kHz */

/* ----------------------------------------------------------------------------
 * 十一、预留功能引脚
 * -------------------------------------------------------------------------- */
#define LIGHT_GPIO      GPIOA
#define LIGHT_PIN       GPIO_Pin_8   /* 灯光，推挽输出，初始低电平 */
#define BUZZER_GPIO     GPIOA
#define BUZZER_PIN      GPIO_Pin_11  /* 蜂鸣器，推挽输出，初始低电平 */

/* ----------------------------------------------------------------------------
 * 十二、摇杆与速度档位参数
 * -------------------------------------------------------------------------- */
#define STICK_CENTER    128          /* 摇杆中点值 */
#define STICK_DEADZONE  18           /* 死区，可实测调整 */
#define GEAR_NUM        3            /* 档位数 */
#define GEAR_SPEED_0    110          /* 低速档最大 PWM（烧驱动后已调低，稳妥） */
#define GEAR_SPEED_1    160          /* 中速档最大 PWM */
#define GEAR_SPEED_2    200          /* 高速档最大 PWM */

#endif /* __CONFIG_H */
