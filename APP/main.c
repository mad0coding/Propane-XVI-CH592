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
		LED_SET(KEY_STATE);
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
    // GPIOA_SetBits(bTXD1);
    // GPIOA_ModeCfg(bTXD1, GPIO_ModeOut_PP_5mA);
    // UART1_DefInit();
	GPIOA_ModeCfg(bTXD1, GPIO_ModeOut_PP_5mA); // LED
	GPIOB_ModeCfg(bRXD0, GPIO_ModeIN_PU); // KEY

	GPIOA_SetBits(bTXD1_);
	GPIOB_ModeCfg(bTXD1_, GPIO_ModeOut_PP_5mA);
	GPIOB_ModeCfg(bRXD1_, GPIO_ModeIN_PU);
	//UART1_DefInit();
	UART1_BaudRateCfg(115200);
	R8_UART1_FCR = (2 << 6) | RB_FCR_TX_FIFO_CLR | RB_FCR_RX_FIFO_CLR | RB_FCR_FIFO_EN; // FIFO打开
	R8_UART1_LCR = RB_LCR_WORD_SZ; // 8bit数据
	R8_UART1_IER = RB_IER_TXD_EN | RB_IER_RECV_RDY | RB_IER_THR_EMPTY; // 使能输出 使能接收中断 发送完成中断
	R8_UART1_DIV = 1;
	R16_PIN_ALTERNATE |= RB_PIN_UART1; // 引脚重映射
	UART1_ByteTrigCfg(UART_4BYTE_TRIG); // FIFO触发点4字节
	//trigB = 7;
	// UART1_INTCfg(ENABLE, RB_IER_RECV_RDY | RB_IER_LINE_STAT);
	// PFIC_EnableIRQ(UART1_IRQn);
	FlashBuf[0] = 0; // 测试代码!!!
#endif
    PRINT("%s\n", VER_LIB);
    CH59x_BLEInit();
    HAL_Init();
    GAPRole_PeripheralInit();
    HidDev_Init();
    HidEmu_Init();
	USB_Init();
	// uint8_t s = FLASH_ROM_ERASE(4096*0, 4096*1);
    // PRINT("FLASH_ROM_ERASE=%02x\n", s);while(1);
    Main_Circulation();
}

/******************************** endfile @ main ******************************/
