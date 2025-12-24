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

	// 非对齐访问测试
	volatile uint32_t word = 0, *pWord = 0;
	PRINT("Test1 const aligned(4)\n");
	word = *(uint32_t*)(1024*(448-16));
	PRINT("word=%08X\n", word);
	PRINT("Test2 const aligned(2)\n");
	word = *(uint32_t*)(1024*(448-16)+2);
	PRINT("word=%08X\n", word);
	PRINT("Test3 const aligned(1)\n");
	word = *(uint32_t*)(1024*(448-16)+1); // 写死的非对齐访问可被编译器处理为多次访问再拼接
	PRINT("word=%08X\n", word);

	word = 1024*(448-16);
	pWord = (volatile uint32_t*)word;
	PRINT("Test4 volatile aligned(4)\n");
	word = *pWord;
	PRINT("word=%08X\n", word);
	word = 1024*(448-16)+2;
	pWord = (volatile uint32_t*)word;
	PRINT("Test5 volatile aligned(2)\n"); // 指针访问会直接编译成字操作 非对齐会导致HardFault
	word = *pWord;
	PRINT("word=%08X\n", word);
	word = 1024*(448-16)+1;
	pWord = (volatile uint32_t*)word;
	PRINT("Test6 volatile aligned(1)\n");
	word = *pWord;
	PRINT("word=%08X\n", word);
	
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
