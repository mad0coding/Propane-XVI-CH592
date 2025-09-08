/********************************** (C) COPYRIGHT *******************************
 * File Name          : HidBLE.h
 * Author             : L&E
 * Version            : V1.0
 * Date               : 2025/08/04
 * Description        :
 *******************************************************************************/

#ifndef HIDKBD_H
#define HIDKBD_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include "HidUSB.h" // 测试代码!!!

/*********************************************************************
 * CONSTANTS
 */

// Task Events
#define START_DEVICE_EVT          0x0001
#define START_REPORT_EVT          0x0002
#define START_PARAM_UPDATE_EVT    0x0004
#define START_PHY_UPDATE_EVT      0x0008
/*********************************************************************
 * MACROS
 */
// HID keyboard input report length
#define HID_KEYBOARD_IN_RPT_LEN              19//8


#define KEY_STATE			(!GPIOB_ReadPortPin(bRXD0))
#define LED_INV				GPIOA_InverseBits(bTXD1)
#define LED_ON				GPIOA_SetBits(bTXD1)
#define LED_OFF				GPIOA_ResetBits(bTXD1)
#define LED_SET(state)		do{(state) ? LED_ON : LED_OFF;}while(0)

/*********************************************************************
 * FUNCTIONS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */

/*
 * Task Initialization for the BLE Application
 */
extern void HidEmu_Init(void);

/*
 * Task Event Processor for the BLE Application
 */
extern uint16_t HidEmu_ProcessEvent(uint8_t task_id, uint16_t events);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
