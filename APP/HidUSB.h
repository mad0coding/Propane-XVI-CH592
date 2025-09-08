/********************************** (C) COPYRIGHT *******************************
 * File Name          : HidUSB.h
 * Author             : L&E
 * Version            : V1.0
 * Date               : 2025/08/04
 * Description        :
 *******************************************************************************/

#ifndef _HIDUSB_H
#define _HIDUSB_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include "CH59x_common.h"
#include "CONFIG.h"

#include "HidBLE.h"
#include "hidkbdservice.h"
#include "hiddev.h"

/*********************************************************************
 * CONSTANTS
 */


/*********************************************************************
 * MACROS
 */
#define HID_EPIN_ADDR						0x81U // HID使用上行端点1
#define HID_EPOUT_ADDR						0x01U // HID使用下行端点1
#define CUSTOM_HID_EPIN_ADDR				0x82U // 自定义HID使用上行端点2
#define CUSTOM_HID_EPOUT_ADDR				0x02U // 自定义HID使用下行端点2
#define RGB_HID_EPIN_ADDR					0x83U // RGB自定义HID使用上行端点3
#define RGB_HID_EPOUT_ADDR					0x03U // RGB自定义HID使用下行端点3

#define ENDP0_SIZE			64 // 端点0数据包大小
#define ENDP1_IN_SIZE			22 // HID端点IN数据包大小
#define ENDP1_OUT_SIZE			64 // HID端点OUT数据包大小
#define ENDP2_IN_SIZE			64 // 自定义HID端点IN数据包大小
#define ENDP2_OUT_SIZE			64 // 自定义HID端点OUT数据包大小
#define ENDP3_IN_SIZE			64 // RGB自定义HID端点IN数据包大小
#define ENDP3_OUT_SIZE			64 // RGB自定义HID端点OUT数据包大小

#define USBD_MAX_NUM_INTERFACES				3 // 接口个数
#define USBD_HID_INTERFACE					0 // HID接口编号
#define USBD_CUSTOM_HID_INTERFACE			1 // 自定义HID接口编号
#define USBD_RGB_HID_INTERFACE				2 // RGB自定义HID接口编号

#define HID_FS_BINTERVAL			0x1 // HID轮询间隔
#define CUSTOM_HID_FS_BINTERVAL		0x1 // 自定义HID轮询间隔
#define RGB_HID_FS_BINTERVAL		0x1 // RGB自定义HID轮询间隔


/*********************************************************************
 * GLOBAL VARIABLES
 */

extern uint8_t USB_EpBusy[4]; // 端点上传忙标志

/*********************************************************************
 * FUNCTIONS
 */

void USB_Init(void); // USB 初始化

void USB_EP1_Send(uint8_t *buf, uint8_t len); // 端点1数据发送
void USB_EP2_Send(uint8_t *buf, uint8_t len); // 端点2数据发送

/*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
