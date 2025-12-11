#ifndef _RGBDRV_H_
#define _RGBDRV_H_

#include "CH59x_common.h"

// #include "CH549.H"
// #include "DEBUG.H"
// #include <intrins.h>
// #include <stdlib.h>

// #include "ALK_Rgb.h"

// NOP延时
// #define WS_NOP_BIT0		_nop_();
// #define WS_NOP_BIT1		_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();

// #define WS_DOUT		P2_7
// #define PWM_R		PWM_DATA5
// #define PWM_G		PWM_DATA2
// #define PWM_B		PWM_DATA4

extern uint8_t frameBuf[3*17]; // 测试代码

void ClearKeyRGB(void); // 清除键盘RGB
void RgbMap(void); // 键盘RGB映射
void WsWrite(uint8_t num); // 写入灯



#endif

