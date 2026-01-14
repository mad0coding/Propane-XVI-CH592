#ifndef _ALK_IF_H_
#define _ALK_IF_H_

#include "ALK_Def.h"

#include "BasicIO.h"


#define ALK_Rand		(rand() ^ ALK_Systime) // 随机数获取

#define ALK_Systime		alkSystime

#define ALK_ENDIAN				0 // 字节序 0小端 1大端
#define ALK_UNALIGNED_SUPPORT	0 // 非对齐访问支持 0不支持 1支持

// 平台数据访问
#if (ALK_ENDIAN == 0)	// 小端
#define GET_U16_BE_ALIGNED(addr)	GET_U16_BE_BYTES(addr)
#define GET_U16_BE(addr)			GET_U16_BE_BYTES(addr)
#define GET_U32_BE_ALIGNED(addr)	GET_U32_BE_BYTES(addr)
#define GET_U32_BE(addr)			GET_U32_BE_BYTES(addr)
#define GET_U16_LE_ALIGNED(addr)	GET_U16_DIRECT(addr)
#define GET_U32_LE_ALIGNED(addr)	GET_U32_DIRECT(addr)
	#if (ALK_UNALIGNED_SUPPORT == 0)	// 不支持非对齐访问
#define GET_U16_LE(addr)			GET_U16_LE_BYTES(addr)
#define GET_U32_LE(addr)			GET_U32_LE_BYTES(addr)
	#else								// 支持非对齐访问
#define GET_U16_LE(addr)			GET_U16_DIRECT(addr)
#define GET_U32_LE(addr)			GET_U32_DIRECT(addr)
	#endif // ALK_UNALIGNED_SUPPORT
#else					// 大端
#define GET_U16_LE_ALIGNED(addr)	GET_U16_LE_BYTES(addr)
#define GET_U16_LE(addr)			GET_U16_LE_BYTES(addr)
#define GET_U32_LE_ALIGNED(addr)	GET_U32_LE_BYTES(addr)
#define GET_U32_LE(addr)			GET_U32_LE_BYTES(addr)
#define GET_U16_BE_ALIGNED(addr)	GET_U16_DIRECT(addr)
#define GET_U32_BE_ALIGNED(addr)	GET_U32_DIRECT(addr)
	#if (ALK_UNALIGNED_SUPPORT == 0)	// 不支持非对齐访问
#define GET_U16_BE(addr)			GET_U16_ALIGNED(addr)
#define GET_U32_BE(addr)			GET_U32_DIRECT(addr)
	#else								// 支持非对齐访问
#define GET_U16_BE(addr)			GET_U16_BE_BYTES(addr)
#define GET_U32_BE(addr)			GET_U32_BE_BYTES(addr)
	#endif // ALK_UNALIGNED_SUPPORT
#endif // ALK_ENDIAN

// 通用数据访问
#define GET_U8(addr)				(*(ALK_U8*)(addr)) // 获取8位数
#define GET_U16_DIRECT(addr)		(*(ALK_U16*)(addr)) // 直接获取16位数
#define GET_U32_DIRECT(addr)		(*(ALK_U32*)(addr)) // 直接获取32位数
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

