#ifndef _BASICIO_H_
#define _BASICIO_H_

#include "CH59x_common.h"


//XDATA地址分配
// #define XBASE_EP0_BUF		(XBASE_FLASH_BUF - 64*7)
// #define XBASE_EP1_BUF		(XBASE_EP0_BUF + 64*1)
// #define XBASE_EP2_BUF		(XBASE_EP0_BUF + 64*3)
// #define XBASE_EP3_BUF		(XBASE_EP0_BUF + 64*5)
// #define XBASE_FLASH_BUF		(1024+512)

//IO定义
#define Y_HIGH(y)	GPIOA_SetBits((GPIO_Pin_6 << (y - 1)))
#define Y_LOW(y)	GPIOA_ResetBits((GPIO_Pin_6 << (y - 1)))
#define Y_HIGH_ALL	GPIOA_SetBits((GPIO_Pin_6 * 0xF))
#define Y_LOW_ALL	GPIOA_ResetBits((GPIO_Pin_6 * 0xF))
#define X1_PIN		GPIO_Pin_6
#define X2_PIN		GPIO_Pin_0
#define X3_PIN		GPIO_Pin_15
#define X4_PIN		GPIO_Pin_14
#define READ_X_ALL	GPIOB_ReadPort()
// #define GET_X1		(!GPIOB_ReadPortPin(GPIO_Pin_6))
// #define GET_X2		(!GPIOB_ReadPortPin(GPIO_Pin_0))
// #define GET_X3		(!GPIOB_ReadPortPin(GPIO_Pin_15))
// #define GET_X4		(!GPIOB_ReadPortPin(GPIO_Pin_14))

#define GET_KA		(!GPIOA_ReadPortPin(GPIO_Pin_10))
#define GET_KE1		(!GPIOB_ReadPortPin(GPIO_Pin_22))
#define GET_KE2		(!GPIOA_ReadPortPin(GPIO_Pin_4))

#define BASIC_GATE_ON	(R32_PB_DIR |= GPIO_Pin_13) // PP low
#define BASIC_GATE_OFF	(R32_PB_DIR &= ~GPIO_Pin_13) // Floating
#define LIGHT_GATE_ON	(R32_PB_DIR |= GPIO_Pin_12)
#define LIGHT_GATE_OFF	(R32_PB_DIR &= ~GPIO_Pin_12)


// #define KP_E1	P2_6
// #define KP_E2	P0_0
// #define KP_R	P1_5

// #define KP_E1A	P2_4
// #define KP_E1B	P2_2//INT0_
// #define KP_E1C	P3_7//INT3
// #define KP_E2A	P0_1
// #define KP_E2B	P0_3
// #define KP_E2C	P5_7

#define BUZZ_PWM	R16_PWM9_DATA // 蜂鸣器驱动占空比
#define BUZZ_CYCLE	R32_PWM_REG_CYCLE // 蜂鸣器驱动周期


#define ANA_MID(i)		Adc_Set_Mid[0 + (i)]
#define ANA_UP(i)		Adc_Set_Mid[2 + (i)]
#define ANA_DOWN(i)		Adc_Set_Mid[4 + (i)]
#define ANA_MAX(i)		Adc_Set_Mid[6 + (i)]
#define ANA_MIN(i)		Adc_Set_Mid[8 + (i)]

//时间监测 测试代码
#define TICK_SOURSE			((TH0 << 8) | TL0)
#define TICK_START(t)		do{ tickStart = (t); }while(0)
#define TICK_END(t)			do{ tickEnd = (t); tickDif = tickEnd - tickStart; }while(0)
#define TICK_END_TH(t, th)	do{ tickEnd = (t) - tickStart; if(tickEnd > th) tickDif = tickEnd; }while(0)
// extern UINT16D tickStart, tickEnd, tickDif;

// extern uint32_t Systime;//系统时间

// extern UINT16D TONE_TIMValue;//声调定时器计数值
// extern UINT16D buzzTimVol;//声调定时器延时值
// extern uint8_t cmdBuzzTone, cmdBuzzVol; // 命令音符 命令音量

// extern UINT8D EC1val, EC2val;
// extern bit EC1freq, EC2freq;

// extern uint16_t adcValue[];
// extern uint16_t Adc_Set_Mid[];
// extern UINT8D keyFltNum;//按键滤波参数

// extern uint8_t debugBuf[];


// void ArrayInit(void);//数组初始化
// void AdcRead(void);//摇杆读取
// void EcRead(void); // 旋钮读取
void KeyRead(void); // 按键读取
// void KeyFilter(uint8_t ts);//按键滤波

// void GetTime(void);//时间获取

// void BuzzHandle(void);//蜂鸣器处理

// void MultiFunc(void);//功能集合函数


#endif




