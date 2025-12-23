/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : L&E
 * Version            : V1.0
 * Date               : 2025/08/04
 * Description        : 蓝牙键盘应用主函数及任务系统初始化
 *******************************************************************************/

#include "CONFIG.h"
#include "HAL.h"
#include "hiddev.h"
#include "HidBLE.h"
#include "HidUSB.h"
#include "BasicIO.h"
#include "RgbDrv.h"
#include "ParaConfig.h"

/*********************************************************************
 * GLOBAL TYPEDEFS
 */
__attribute__((aligned(4))) uint32_t MEM_BUF[BLE_MEMHEAP_SIZE / 4];

#if(defined(BLE_MAC)) && (BLE_MAC == TRUE)
const uint8_t MacAddr[6] = {0x84, 0xC2, 0xE4, 0x03, 0x02, 0x02};
#endif

/*********************************************************************
 * @fn      Main_Circulation
 *
 * @brief   主循环
 *
 * @return  none
 */
__HIGH_CODE
__attribute__((noinline))
void Main_Circulation()
{
	while(1){
		TMOS_SystemProcess();
	}
}

/*********************************************************************
 * @fn      main
 *
 * @brief   主函数
 *
 * @return  none
 */
int main(void)
{
#if (defined(DCDC_ENABLE)) && (DCDC_ENABLE == TRUE)
	PWR_DCDCCfg(ENABLE);
#endif
	SetSysClock(CLK_SOURCE_PLL_60MHz);
#if (defined(HAL_SLEEP)) && (HAL_SLEEP == TRUE)
	GPIOA_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);
	GPIOB_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);
#endif
#if (defined(DEBUG)) || 1
	// GPIOA_SetBits(bTXD1); // PA9
	// GPIOA_ModeCfg(bTXD1, GPIO_ModeOut_PP_5mA);
	UART1_BaudRateCfg(115200);
	R8_UART1_DIV = 1;
	R8_UART1_FCR = (2 << 6) | RB_FCR_TX_FIFO_CLR | RB_FCR_RX_FIFO_CLR | RB_FCR_FIFO_EN; // FIFO打开
	R8_UART1_LCR = RB_LCR_WORD_SZ; // 8bit数据
	R8_UART1_IER = RB_IER_TXD_EN; // 使能输出
#endif

	PWMX_CLKCfg(7); // 预分频 Fbase = Fsys/7
	PWMX_16bit_CycleCfg(65000-1); // 16位数据宽度 Ncyc = RB_PWM_CYC_VALUE + 1
	PWMX_16bit_ACTOUT(CH_PWM9, 0, High_Level, ENABLE); // PWM9 - 0%占空比
	GPIOB_ModeCfg(GPIO_Pin_7, GPIO_ModeOut_PP_20mA); // BUZZ

	GPIOB_ModeCfg(GPIO_Pin_6, GPIO_ModeIN_PU);	// X1
	GPIOB_ModeCfg(GPIO_Pin_0, GPIO_ModeIN_PU);	// X2
	GPIOB_ModeCfg(GPIO_Pin_15, GPIO_ModeIN_PU);	// X3
	GPIOB_ModeCfg(GPIO_Pin_14, GPIO_ModeIN_PU);	// X4
	GPIOA_ModeCfg(GPIO_Pin_6, GPIO_ModeOut_PP_5mA);	// Y1
	GPIOA_ModeCfg(GPIO_Pin_7, GPIO_ModeOut_PP_5mA);	// Y2
	GPIOA_ModeCfg(GPIO_Pin_8, GPIO_ModeOut_PP_5mA);	// Y3
	GPIOA_ModeCfg(GPIO_Pin_9, GPIO_ModeOut_PP_5mA);	// Y4
	Y_HIGH_ALL; // 全部行拉高

	GPIOB_ModeCfg(GPIO_Pin_22, GPIO_ModeIN_PU);	// KE1
	GPIOB_ModeCfg(GPIO_Pin_23, GPIO_ModeIN_PU);	// EC1A
	GPIOB_ModeCfg(GPIO_Pin_4, GPIO_ModeIN_PU);	// EC1B
	GPIOA_ModeCfg(GPIO_Pin_4, GPIO_ModeIN_PU);	// KE2
	GPIOA_ModeCfg(GPIO_Pin_11, GPIO_ModeIN_PU);	// EC2A
	GPIOA_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);	// EC2B

	GPIOB_ITModeCfg(GPIO_Pin_4, GPIO_ITMode_FallEdge);	// EC1B 下降沿中断
	GPIOA_ITModeCfg(GPIO_Pin_12, GPIO_ITMode_FallEdge);	// EC2B 下降沿中断
	PFIC_EnableIRQ(GPIO_B_IRQn); // PB中断使能
	PFIC_EnableIRQ(GPIO_A_IRQn); // PA中断使能

	GPIOA_ModeCfg(GPIO_Pin_13, GPIO_ModeIN_Floating); // ABAT
	GPIOA_ModeCfg(GPIO_Pin_14, GPIO_ModeOut_PP_5mA); // MOSI

	GPIOA_ModeCfg(GPIO_Pin_15, GPIO_ModeIN_Floating);	// AAX
	GPIOA_ModeCfg(GPIO_Pin_5, GPIO_ModeIN_Floating);	// AAY
	GPIOA_ModeCfg(GPIO_Pin_10, GPIO_ModeIN_PU);			// KA

	GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_Floating);	// GATEK
	GPIOB_ModeCfg(GPIO_Pin_13, GPIO_ModeIN_Floating);	// GATER
	
	R32_PIN_CONFIG2 = 0x3080E3E0; // 关闭部分数字输入
	
	
	R8_SPI0_CLOCK_DIV = 18; // 主频分频值 对应60MHz主频
	R8_SPI0_CTRL_MOD = RB_SPI_ALL_CLEAR; // 状态清零
	R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE; // 主机模式 仅使能MOSI输出
	R8_SPI0_CTRL_CFG = 0; // 高位在前 DMA不循环 先不启动DMA

	ParaLoad(); // 参数读取

	BASIC_GATE_ON; LIGHT_GATE_ON; //DelayUs(1);

	uint8_t bufGRB[] = {0x01, 0x00, 0x00,	0x00, 0x01, 0x00,	0x00, 0x00, 0x01,
						0x00, 0x01, 0x01,	0x01, 0x00, 0x01,	0x01, 0x01, 0x00};

	for(int i = 0; i < 2; i++){
		memcpy(frameBuf + 3*i, bufGRB, 3);
	}
	WsWrite(2);

	// uint8_t a = 5, b = 1;
	// while(1){
	// 	a = (a + 1) % 6;
	// 	for(int i = -255; i < 256; i++){
	// 		b = 255 - (i > 0 ? i : -i);
	// 		uint8_t buf[3];
	// 		for(int i = 0; i < 3; i++) buf[i] = bufGRB[a*3 + i] * b;
	// 		for(int i = 0; i < 16+1; i++){
	// 			memcpy(frameBuf + 3*i, buf, 3);
	// 		}
	// 		WsWrite(17);
	// 		DelayMs(10);
	// 	}
	// }

	ADC_ExtSingleChSampInit(SampleFreq_3_2, ADC_PGA_1_4); // 3.2M时钟(采样率约为其1/18) 1/4增益
	adcCalib = ADC_DataCalib_Rough(); // 检测ADC内部偏差
	ADC_ChannelCfg(ADC_CH_V); // SCAN_CH0
	R32_ADC_SCAN_CFG1 = ADC_CH_X | (ADC_CH_Y << 4); // SCAN_CH1 SCAN_CH2
	R32_ADC_SCAN_CFG2 = RB_ADC_IF_SCAN_END | RB_ADC_SCAN_SEL | ((3 - 1) << 16); // 清结束标志 选ADC而非TKEY 3个通道
	ADC_AutoConverCycle(0); // 采样周期为 (256-0)*16个系统时钟
	R8_ADC_CONVERT = 0; // 清ADC转换完成标志
	ADC_DMACfg(ENABLE, (uint32_t)&adcBuf[0], (uint32_t)&adcBuf + sizeof(adcBuf), ADC_Mode_LOOP); // 循环DMA配置
	ADC_StartAutoDMA(); // DMA启动

	R32_TMR0_CNT_END = TIMER_MAX; // 定时器计数上限
	R8_TMR0_CTRL_MOD = RB_TMR_ALL_CLEAR; // 定时器各标志清零
	R8_TMR0_CTRL_MOD = RB_TMR_COUNT_EN; // 使能计数

	// 测试结果
	/*
	len    memcpy  0       1       2   tmos      0       1      2
	RAM to RAM
	l=    1 t=    200     155     130 tmos=     90      81      81
	l=    2 t=    243     199     173 tmos=    101      92      94
	l=    4 t=    314     268     261 tmos=    123     114     113
	l=   10 t=    407     551     543 tmos=    186     178     178
	l=   20 t=    490     991     982 tmos=    284     278     280
	l=   32 t=    601    1517    1511 tmos=    404     400     400
	l=   64 t=    731    2920    2916 tmos=    724     718     718 // 以上TMOS一直优势
	l=  100 t=    906    4497    4494 tmos=   1087    1078    1078 // 以下对齐情况TMOS劣势
	l=  256 t=   1472   11324   11324 tmos=   2649    2644    2642
	l=  512 t=   2632   22551   22578 tmos=   5212    5206    5211
	l= 1024 t=   4835   45004   45013 tmos=  10341   10334   10332
	l= 2048 t=   9306   89912   90010 tmos=  20594   20588   20589 // 非4字节对齐情况TMOS始终优势
	ROM to RAM
	l=    1 t=    226     180     180 tmos=    103      97      97
	l=    2 t=    301     255     236 tmos=    133     124     124
	l=    4 t=    341     386     386 tmos=    187     164     160
	l=   10 t=    527     855     855 tmos=    312     304     304
	l=   20 t=    622    1605    1605 tmos=    536     513     513
	l=   32 t=    847    2505    2505 tmos=    797     774     774 // 以上TMOS一直优势
	l=   64 t=   1136    4907    4905 tmos=   1493    1470    1470 // 以下对齐情况TMOS劣势
	l=  100 t=   1502    7605    7605 tmos=   2282    2253    2253
	l=  256 t=   2816   19305   19308 tmos=   5668    5648    5646
	l=  512 t=   5346   38509   38505 tmos=  11242   11213   11215
	l= 1024 t=  10306   76905   76905 tmos=  22381   22352   22356
	l= 2048 t=  20243  153705  153705 tmos=  44657   44626   44632 // 非4字节对齐情况TMOS始终优势
	*/

	uint16_t lenVals[] = {1,2,4,10,20,32,64,100,256,512,1024,2048};
	PRINT("RAM to RAM\n");
	for(uint8_t i = 0; i < sizeof(lenVals)/2; i++){
		uint16_t len = lenVals[i];
		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, FlashBuf + 2048, len);
		TICK_END(TICK_SOURSE);
		PRINT("l=%5d t=%7d ", len, tickDif);

		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, FlashBuf + 2048 + 1, len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, FlashBuf + 2048 + 2, len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, FlashBuf + 2048, len);
		TICK_END(TICK_SOURSE);
		PRINT("tmos=%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, FlashBuf + 2048 + 1, len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, FlashBuf + 2048 + 2, len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d\n", tickDif);
	}
	PRINT("ROM to RAM\n");
	for(uint8_t i = 0; i < sizeof(lenVals)/2; i++){
		uint16_t len = lenVals[i];
		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, (const uint8_t*)(1024*400 + 0), len);
		TICK_END(TICK_SOURSE);
		PRINT("l=%5d t=%7d ", len, tickDif);

		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, (const uint8_t*)(1024*400 + 1), len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		memcpy(FlashBuf, (const uint8_t*)(1024*400 + 2), len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, (const uint8_t*)(1024*400 + 0), len);
		TICK_END(TICK_SOURSE);
		PRINT("tmos=%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, (const uint8_t*)(1024*400 + 1), len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d ", tickDif);

		TICK_START(TICK_SOURSE);
		tmos_memcpy(FlashBuf, (const uint8_t*)(1024*400 + 2), len);
		TICK_END(TICK_SOURSE);
		PRINT("%7d\n", tickDif);
	}
	
	while(1){
		// IoRead(0);
		// KeyDebounce(0);
		// WsWrite(1+16);
		// IoRead(1);
		// KeyDebounce(1);

		// MultiFunc();

		// DelayMs(1);
		// #define DT	(1000)
		// static int32_t oldTime = -DT;
		// if(Systime - oldTime >= DT){
		// 	oldTime += DT;
		// 	PRINT("t=%d\n", Systime);
		// }
	}

	PRINT("%s\n", VER_LIB);
	if(1){
		CH59x_BLEInit();
		HAL_Init();
		GAPRole_PeripheralInit();
		HidDev_Init();
		HidEmu_Init();
	}
	USB_Init();
	
	Main_Circulation();
}

/******************************** endfile @ main ******************************/
