#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Board.h"
#include "Config.h"

/**
  * 函    数：预留 IO 初始化（灯光、蜂鸣器）
  * 参    数：无
  * 返 回 值：无
  */
void Board_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* 灯光、蜂鸣器：推挽输出，初始低电平 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin   = LIGHT_PIN | BUZZER_PIN;
    GPIO_Init(LIGHT_GPIO, &GPIO_InitStructure);
    GPIO_ResetBits(LIGHT_GPIO, LIGHT_PIN | BUZZER_PIN);
}

/**
  * 函    数：灯光开
  * 参    数：无
  * 返 回 值：无
  */
void Board_LightOn(void)
{
    GPIO_SetBits(LIGHT_GPIO, LIGHT_PIN);
}

/**
  * 函    数：灯光关
  * 参    数：无
  * 返 回 值：无
  */
void Board_LightOff(void)
{
    GPIO_ResetBits(LIGHT_GPIO, LIGHT_PIN);
}

/**
  * 函    数：蜂鸣器开
  * 参    数：无
  * 返 回 值：无
  */
void Board_BuzzerOn(void)
{
    GPIO_SetBits(BUZZER_GPIO, BUZZER_PIN);
}

/**
  * 函    数：蜂鸣器关
  * 参    数：无
  * 返 回 值：无
  */
void Board_BuzzerOff(void)
{
    GPIO_ResetBits(BUZZER_GPIO, BUZZER_PIN);
}

/**
  * 函    数：蜂鸣器短鸣
  * 参    数：ms  鸣叫时长（毫秒）
  * 返 回 值：无
  */
void Board_BuzzerBeep(uint16_t ms)
{
    Board_BuzzerOn();
    Delay_ms(ms);
    Board_BuzzerOff();
}
