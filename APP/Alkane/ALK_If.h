#ifndef _ALK_IF_H_
#define _ALK_IF_H_

#include "ALK_Def.h"

#include "BasicIO.h"


#define ALK_Rand		(rand() ^ ALK_Systime) // 随机数获取

#define ALK_Systime		alkSystime

// 本平台数据访问

// 通用数据访问
#define GET_U8(addr)				(*(ALK_U8*)(addr)) // 获取8位数
#define GET_U16_ALIGNED(addr)		(*(ALK_U16*)(addr)) // 以对齐地址直接获取16位数
#define GET_U32_ALIGNED(addr)		(*(ALK_U32*)(addr)) // 以对齐地址直接获取32位数
#define GET_U16_BE_BYTES(addr)		((ALK_U16)((ALK_U8*)(addr)[0]<<8 | (ALK_U8*)(addr)[1])) // 以大端字节序获取16位数
#define GET_U16_LE_BYTES(addr)		((ALK_U16)((ALK_U8*)(addr)[1]<<8 | (ALK_U8*)(addr)[0])) // 以小端字节序获取16位数
#define GET_U32_BE_BYTES(addr)		((ALK_U32)((ALK_U8*)(addr)[0]<<24 | (ALK_U8*)(addr)[1]<<16 | \
												(ALK_U8*)(addr)[2]<<8 | (ALK_U8*)(addr)[3])) // 以大端字节序获取32位数
#define GET_U32_LE_BYTES(addr)		((ALK_U32)((ALK_U8*)(addr)[3]<<24 | (ALK_U8*)(addr)[2]<<16 | \
												(ALK_U8*)(addr)[1]<<8 | (ALK_U8*)(addr)[0])) // 以小端字节序获取32位数



extern ALK_U32 alkSystime; // ALK系统时间

extern ALK_U8C TURN_L90[16]; // 左旋按键映射矩阵
extern ALK_U8C TURN_R90[16]; // 右旋按键映射矩阵



ALK_U8 KeyiRemap(ALK_U8 keyi, ALK_U8 oldDir, ALK_U8 newDir); // 按键位置重映射

void ParaUpdate(ALK_U8 pos); // 参数更新


#endif

