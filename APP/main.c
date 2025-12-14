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
__attribute__((aligned(4))) uint16_t adcBuff[40] = {0};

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
	while(1)
	{
		TMOS_SystemProcess();
		// 测试代码!!!
		// if(GET_KE1){
		// 	BUZZ_CYCLE = 65000;
		// 	BUZZ_PWM = 600;
		// }
		// else if(GET_KE2){
		// 	BUZZ_CYCLE = 6500*3;
		// 	BUZZ_PWM = 600;
		// }
		// else if(GET_KA){
		// 	BUZZ_CYCLE = 6500;
		// 	BUZZ_PWM = 600;
		// }
		// else BUZZ_PWM = 0;
		KeyRead();
		// DelayMs(1);
		// PRINT("%s\n", VER_LIB);
		// BASIC_GATE_ON;
		// DelayMs(1);
		// BASIC_GATE_OFF;
		// DelayMs(1);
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

	// GPIOB_ModeCfg(GPIO_Pin_6, GPIO_ModeOut_PP_5mA);		// X1
	// GPIOB_ModeCfg(GPIO_Pin_0, GPIO_ModeOut_PP_5mA);		// X2
	// GPIOB_ModeCfg(GPIO_Pin_15, GPIO_ModeOut_PP_5mA);	// X3
	// GPIOB_ModeCfg(GPIO_Pin_14, GPIO_ModeOut_PP_5mA);	// X4
	// GPIOA_ModeCfg(GPIO_Pin_6, GPIO_ModeIN_PD);	// Y1
	// GPIOA_ModeCfg(GPIO_Pin_7, GPIO_ModeIN_PD);	// Y2
	// GPIOA_ModeCfg(GPIO_Pin_8, GPIO_ModeIN_PD);	// Y3
	// GPIOA_ModeCfg(GPIO_Pin_9, GPIO_ModeIN_PD);	// Y4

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
	DelayMs(1000);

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

	int16_t adcCalib = ADC_DataCalib_Rough(); // 检测ADC内部偏差
	PRINT("adcCalib = %d\n", adcCalib);

	ADC_ChannelCfg(ADC_CH_V);

	for(uint8_t i = 0; i < 20; i++){ // 连续采样20次
		adcBuff[i] = ADC_ExcutSingleConver() + adcCalib*0;
	}

	for(uint8_t i = 0; i < 20; i++) PRINT("%d \n", adcBuff[i]);

	PRINT("\n3.Single channel DMA sampling...\n");
	ADC_ChannelCfg(ADC_CH_X);
	ADC_AutoConverCycle(192); // 采样周期为 (256-192)*16个系统时钟
	R8_ADC_CONVERT = 0; // 清ADC转换完成标志
	ADC_DMACfg(ENABLE, (uint32_t)&adcBuff[0], (uint32_t)&adcBuff[10], ADC_Mode_Single);
	// PFIC_EnableIRQ(ADC_IRQn);
	ADC_StartAutoDMA();
	while(!(R8_ADC_DMA_IF & RB_ADC_IF_DMA_END)); // 等待DMA完成
	ADC_DMACfg(DISABLE, 0, 0, 0);
	for(uint8_t i = 0; i < 20; i++) PRINT("%d \n", adcBuff[i]);

	while(1){
		ADC_ChannelCfg(ADC_CH_X);
		adcBuff[0] = ADC_ExcutSingleConver();
		ADC_ChannelCfg(ADC_CH_Y);
		adcBuff[1] = ADC_ExcutSingleConver();

		adcBuff[0] = adcBuff[0] + adcCalib; adcBuff[1] = adcBuff[1] + adcCalib;
		PRINT("X4 %d	Y4 %d\n", adcBuff[0], adcBuff[1]);

		DelayMs(50);
	}

	PRINT("%s\n", VER_LIB);
	if(1*0){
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
