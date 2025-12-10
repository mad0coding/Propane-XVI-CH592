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

/*********************************************************************
 * GLOBAL TYPEDEFS
 */
__attribute__((aligned(4))) uint32_t MEM_BUF[BLE_MEMHEAP_SIZE / 4];

__attribute__((aligned(4))) uint8_t FlashBuf[4096+512];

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
	// R8_UART1_IER = RB_IER_TXD_EN; // 使能输出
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
	
	DelayMs(100);
	
	R8_SPI0_CLOCK_DIV = 18; // 主频分频值 对应60MHz主频
	R8_SPI0_CTRL_MOD = RB_SPI_ALL_CLEAR; // 状态清零
	R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE; // 主机模式 仅使能MOSI输出
	R8_SPI0_CTRL_CFG |= RB_SPI_AUTO_IF;     // 访问BUFFER/FIFO自动清除IF_BYTE_END标志
	R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE; // 不启动DMA方式

	BASIC_GATE_ON; LIGHT_GATE_ON; //DelayUs(1);

	SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
	SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);
	SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
	SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
	SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);
	SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);

	DelayMs(1000);

	while(1){
		for(int i = 0; i < 16+1; i++){
			SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
		}
		DelayMs(1000);
		for(int i = 0; i < 16+1; i++){
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
			SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
		}
		DelayMs(1000);
		for(int i = 0; i < 16+1; i++){
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
			SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);SPI0_MasterSendByte(0x88);
			SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);SPI0_MasterSendByte(0xEE);
		}
		DelayMs(1000);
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
	FlashBuf[0] = 0; // 测试代码!!!
	// uint8_t s = FLASH_ROM_ERASE(4096*0, 4096*1);
	// PRINT("FLASH_ROM_ERASE=%02x\n", s);while(1);
	Main_Circulation();
}

/******************************** endfile @ main ******************************/
