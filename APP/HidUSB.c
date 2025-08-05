/********************************** (C) COPYRIGHT *******************************
 * File Name          : HidUSB.c
 * Author             : L&E
 * Version            : V1.0
 * Date               : 2025/08/05
 * Description        : 模拟USB复合设备及自定义HID通信
 *******************************************************************************/

#include "HidUSB.h"

#include "CH59x_common.h"
#include "CONFIG.h"


// 设备描述符
static const uint8_t MyDevDescr[] = { // 设备描述符
	0x12,//1. 第一个字节 0x12 表示该设备描述符的长度为 18 字节。
	0x01,//2. 第二个字节 0x01 表示该描述符的类型为设备描述符 (Device Descriptor)。
	0x00,//3. 第三个字节 0x00 表示USB规范的版本号 (USB Specification Release Number) 的低字节。
	0x02,//4. 第四个字节 0x02 表示USB规范的版本号的高字节。
	0x00,//5. 第五个字节 0x00 表示该设备的设备类代码 (Device Class Code)。
	0x00,//6. 第六个字节 0x00 表示该设备的设备子类代码 (Device Subclass Code)。
	0x00,//7. 第七个字节 0x00 表示该设备的设备协议代码 (Device Protocol Code)。
	ENDP0_SIZE,//8. 第八个字节表示该设备的最大包长度 (Max Packet Size)。
	VendorID & 0xFF,//9. 第九个字节表示该设备的厂商ID (Vendor ID) 的低字节。
	VendorID >> 8,//10. 第十个字节表示该设备的厂商ID的高字节。
	ProductID & 0xFF,//11. 第十一个字节表示该设备的产品ID (Product ID) 的低字节。
	ProductID >> 8,//12. 第十二个字节表示该设备的产品ID的高字节。
	0x00,//13. 第十三个字节 0x00 表示该设备的设备版本号 (Device Release Number) 的低字节。
	0x01,//14. 第十四个字节 0x01 表示该设备的设备版本号的高字节。
	0x01,//15. 第十五个字节 0x01 表示该设备的制造商字符串描述符索引 (Manufacturer String Index)。
	0x02,//16. 第十六个字节 0x02 表示该设备的产品字符串描述符索引 (Product String Index)。
	0x03,//17. 第十七个字节 0x00 表示该设备的序列号字符串描述符索引 (Serial Number String Index)。
	0x01//18. 第十八个字节 0x01 表示该设备支持的配置数目 (Number of Configurations)。
};

/*HID类报文描述符*/
static const uint8_t KeyRepDesc[/*285*/] = { // HID报文描述符
	//键盘
	0x05, 0x01,					//	USAGE_PAGE (Generic Desktop)
	0x09, 0x06,					//	USAGE (Keyboard)
	0xa1, 0x01,					//	COLLECTION (Application)
	0x85, 0x01,					//		REPORT_ID (1)
	0x05, 0x07,					//		USAGE_PAGE (Keyboard)
	0x19, 0xe0,					//		USAGE_MINIMUM (Keyboard LeftControl)
	0x29, 0xe7,					//		USAGE_MAXIMUM (Keyboard Right GUI)
	0x15, 0x00,					//		LOGICAL_MINIMUM (0)
	0x25, 0x01,					//		LOGICAL_MAXIMUM (1)
	0x75, 0x01,					//		REPORT_SIZE (1)
	0x95, 0x08,					//		REPORT_COUNT (8)
	0x81, 0x02,					//		INPUT (Data,Var,Abs)
	0x95, 0x01,					//		REPORT_COUNT (1)
	0x75, 0x08,					//		REPORT_SIZE (8)
	0x81, 0x03,					//		INPUT (Cnst,Var,Abs)
	
	0x95, 0x13,					//		REPORT_COUNT (19)按键数
	0x75, 0x08,					//		REPORT_SIZE (8)
	0x15, 0x00,					//		LOGICAL_MINIMUM (0)
	0x25, 0x65,					//		LOGICAL_MAXIMUM (101)
	0x05, 0x07,					//		USAGE_PAGE (Keyboard)
	0x19, 0x00,					//		USAGE_MINIMUM (Reserved (no event indicated))
	0x29, 0x65,					//		USAGE_MAXIMUM (Keyboard Application)
	0x81, 0x00,					//		INPUT (Data,Ary,Abs)
	
	0x95, 0x05,					//		REPORT_COUNT (5)
	0x75, 0x01,					//		REPORT_SIZE (1)
	0x05, 0x08,					//		USAGE_PAGE (LEDs)
	0x19, 0x01,					//		USAGE_MINIMUM (Num Lock)
	0x29, 0x05,					//		USAGE_MAXIMUM (Kana)
	0x91, 0x02,					//		OUTPUT (Data,Var,Abs)
	0x95, 0x01,					//		REPORT_COUNT (1)
	0x75, 0x03,					//		REPORT_SIZE (3)
	0x91, 0x03,					//		OUTPUT (Cnst,Var,Abs)
	0xc0,						//	END_COLLECTION
	
	//鼠标
	0x05, 0x01,					//	USAGE_PAGE (Generic Desktop)
	0x09, 0x02,					//	USAGE (Mouse)
	0xa1, 0x01,					//	COLLECTION (Application)
	0x85, 0x02,					//		REPORT_ID (2)
	0x09, 0x01,					//		USAGE (Pointer)
	0xa1, 0x00,					//		COLLECTION (Physical)
	0x05, 0x09,					//			USAGE_PAGE (Button)
	0x19, 0x01,					//			USAGE_MINIMUM (Button 1)
	0x29, 0x03,					//			USAGE_MAXIMUM (Button 3)
	0x15, 0x00,					//			LOGICAL_MINIMUM (0)
	0x25, 0x01,					//			LOGICAL_MAXIMUM (1)
	0x95, 0x03,					//			REPORT_COUNT (3)
	0x75, 0x01,					//			REPORT_SIZE (1)
	0x81, 0x02,					//			INPUT (Data,Var,Abs)
	0x95, 0x01,					//			REPORT_COUNT (1)
	0x75, 0x05,					//			REPORT_SIZE (5)
	0x81, 0x03,					//			INPUT (Cnst,Var,Abs)
	0x05, 0x01,					//			USAGE_PAGE (Generic Desktop)
	0x09, 0x30,					//			USAGE (X)
	0x09, 0x31,					//			USAGE (Y)
	0x09, 0x38,					//			USAGE (Wheel)	
	0x15, 0x81,					//			LOGICAL_MINIMUM (-127)
	0x25, 0x7f,					//			LOGICAL_MAXIMUM (127)
	0x75, 0x08,					//			REPORT_SIZE (8)
	0x95, 0x03,					//			REPORT_COUNT (3)
	0x81, 0x06,					//			INPUT (Data,Var,Rel)Rel相对值,Abs绝对值
	0xc0,						//		END_COLLECTION
	0xc0,						//	END_COLLECTION
	
	//指针位置
	0x05, 0x0d,					// USAGE_PAGE (Digitizers)
	//0x09, 0x02,					// USAGE (Pen)
	0x09, 0x04,					// USAGE (Touch Screen)
	0xa1, 0x01,					// COLLECTION (Application)
	0x85, 0x03,					//		REPORT_ID (3)
	0x09, 0x22,					//		USAGE (Finger)
	//0x09, 0x20,					//		USAGE (Stylus)
	0xa1, 0x00,					//		COLLECTION (Physical)
	0x09, 0x42,					//			USAGE (Tip Switch)
	0x09, 0x44,					//			USAGE (Barrel Switch)
	0x09, 0x3c,					//			USAGE (Invert)
	0x09, 0x45,					//			USAGE (Eraser Switch)
	0x09, 0x32,					//			USAGE (In Range)
	0x15, 0x00,					//			LOGICAL_MINIMUM (0)
	0x25, 0x01,					//			LOGICAL_MAXIMUM (1)
	0x75, 0x01,					//			REPORT_SIZE (1)
	0x95, 0x05,					//			REPORT_COUNT (5)
	0x81, 0x02,					//			INPUT (Data,Var,Abs)
	0x95, 0x01,					//			REPORT_COUNT (1)
	0x75, 0x03,					//			REPORT_SIZE (3)
	0x81, 0x03,					//			INPUT (Cnst,Var,Abs)
	0x75, 0x08,					//			REPORT_SIZE (8)
	0x09, 0x51,					//			USAGE (Contact Identifier)
	0x95, 0x01,					//			REPORT_COUNT (1)
	0x81, 0x02,					//			INPUT (Data,Var,Abs)
	0x05, 0x01,					//			USAGE_PAGE (Generic Desktop)
	0x75, 0x10,					//			REPORT_SIZE (16)
	0x26, 0xFF, 0x7F,			//			LOGICAL_MAXIMUM (32767)
	0x46, 0xFF, 0x7F,			//			PHYSICAL_MAXIMUM (32767)
	0x09, 0x30,					//			USAGE (X)
	0x09, 0x31,					//			USAGE (Y)
	0x95, 0x02,					//			REPORT_COUNT (2)
	0x81, 0x02,					//			INPUT (Data,Var,Abs)Rel相对值,Abs绝对值
	0xc0,						//		END_COLLECTION
	0xc0,						//	END_COLLECTION
	
	//媒体控制
	0x05,0x0C,					//	USAGE_PAGE (Consumer)
	0x09,0x01,					//	USAGE (Consumer Control)
	0xA1,0x01,					//	COLLECTION (Applicatior)
	0x85,0x04,					//		REPORT_ID (4)
	0xA1,0x00,					//		COLLECTION(Physical)
	0x09,0xE9,					//			USAGE (Volume Increment)
	0x09,0xEA,					//			USAGE (Volume Decrement)
	0x09,0xE2,					//			USAGE (Mute)
	0x09,0xCD,					//			USAGE (Play/Pause)
	0x09,0xB5,					//			USAGE (Scan Next Track)
	0x09,0xB6,					//			USAGE (Scan Previous Track)
	0x35,0x00,					//			PHYSICAL_MINIMUM (0)
	0x45,0x07,					//			PHYSICAL_MAXIMUM (7)
	0x15,0x00,					//			LOGICAL_MINIMUM (0)
	0x25,0x01,					//			LOCAL_MAXIMUM (1)
	0x75,0x01,					//			REPORT_SIZE (1)
	0x95,0x06,					//			REPORT_COUNT (6)
	0x81,0x02,					//			INPUT (Data,Var,Abs)
	0x75,0x01,					//			REPORT_SIZE (1)
	0x95,0x02,					//			REPORT_COUNT (2)
	0x81,0x01,					//			INPUT (Cnst,Ary,Abs)
	0xC0,						//		END_COLLECTION
	0xC0,						//	END_COLLECTION
	
	// Dial
	0x05,0x01,          		//	USAGE_PAGE(Generic Desktop Controls)
	0x09,0x0E,          		//	LOCAL_USAGE(Reserved)
	0xA1,0x01,          		//	COLLECTION(Applicatior)
	0x85,0x05,          		//		REPORT_ID(5)
	0x05,0x0D,          		//		USAGE_PAGE(Digitizer)
	0x09,0x21,          		//		LOCAL_USAGE(Puck)
	0xA1,0x00,          		//		MAIN_COLLECTION(Physical)
	0x05,0x09,          		//		USAGE_PAGE(Button)
	0x09,0x01,          		//		LOCAL_USAGE(Button 1 (primary/trigger))
	0x95,0x01,          		//		REPORT_COUNT(1)
	0x75,0x01,          		//		REPORT_SIZE(1)
	0x15,0x00,          		//		LOGICAL_MINIMUM(0)
	0x25,0x01,          		//		LOCAL_MAXIMUM(1)
	0x81,0x02,          		//		INPUT(data var absolute NoWrap linear) Input 0.1
	0x05,0x01,          		//		USAGE_PAGE(Generic Desktop Controls)
	0x09,0x37,          		//		LOCAL_USAGE(Dial)
	0x95,0x01,          		//		REPORT_COUNT(1)
	0x75,0x0F,          		//		REPORT_SIZE(15)
	0x55,0x0F,          		//		UNIT_EXPONENT(15)
	0x65,0x14,          		//		REPORT_UNIT(20)
	0x36,0xF0,0xF1,     		//		PHYSICAL_MINIMUM(61936)
	0x46,0x10,0x0E,     		//		PHYSICAL_MAXIMUM(3600)
	0x16,0xF0,0xF1,     		//		LOGICAL_MINIMUM(-3600)
	0x26,0x10,0x0E,     		//		LOCAL_MAXIMUM(3600)
	0x81,0x06,          		//		INPUT(data var relative NoWrap linear) Input 2.0
	0xC0,               		//		END_COLLECTION
	0xC0,               		//	END_COLLECTION
};
static const uint8_t ComRepDesc[/*34*/] = { // 自定义HID报文描述符
	0x06, 0x00, 0xff, 	// Usage page Vendor defined ( FF00H )
	0x09, 0x01, 		// Local usage 1
	0xa1, 0x01, 		// Collation Application
	0x09, 0x02, 		// Local usage 2
	0x15, 0x00, 		// Logical min ( 0H )
	0x26, 0xff, 0x00,	// Logical max ( FFH )
	0x75, 0x08,  		// Report size ( 08H )
	0x95, 0x40, 		// Report count ( 40H )
	0x81, 0x06,  		// Input ( Data, Relative, Wrap )
	0x09, 0x02, 		// Local usage 2
	0x15, 0x00,  		// Logical min ( 0H )
	0x26, 0xff, 0x00,	// Logical max ( FFH )
	0x75, 0x08, 		// Report size ( 08H )
	0x95, 0x40, 		// Report count ( 40H )
	0x91, 0x06, 		// Output ( Data, Relative, Wrap )
	0xc0,				// END_COLLECTION
};
static const uint8_t RgbRepDesc[/*34*/] = { // RGB自定义HID报文描述符
	0x06, 0x01, 0xff, 	// Usage page Vendor defined ( FF01H )
	0x09, 0x03, 		// Local usage 3
	0xa1, 0x01, 		// Collation Application
	0x09, 0x04, 		// Local usage 4
	0x15, 0x00, 		// Logical min ( 0H )
	0x26, 0xff, 0x00,	// Logical max ( FFH )
	0x75, 0x08,  		// Report size ( 08H )
	0x95, 0x40, 		// Report count ( 40H )
	0x81, 0x06,  		// Input ( Data, Relative, Wrap )
	0x09, 0x04, 		// Local usage 4
	0x15, 0x00,  		// Logical min ( 0H )
	0x26, 0xff, 0x00,	// Logical max ( FFH )
	0x75, 0x08, 		// Report size ( 08H )
	0x95, 0x40, 		// Report count ( 40H )
	0x91, 0x06, 		// Output ( Data, Relative, Wrap )
	0xc0,				// END_COLLECTION
};

// 配置描述符
static const uint8_t MyCfgDescr[] = {//配置描述符
	0x09,	// 1. 第一个字节 0x09 表示该配置描述符的长度为 9 字节
	0x02,	// 2. 第二个字节 0x02 表示该描述符的类型为配置描述符 (Configuration Descriptor)
	9+32+32+32,	// 3. 第三个字节 66 表示配置描述符的总长度 (Total Length) 的低字节
	0x00,	// 4. 第四个字节 0x00 表示配置描述符的总长度的高字节
	USBD_MAX_NUM_INTERFACES,	// 5. 第五个字节 0x02 表示该配置的接口数目 (NumInterfaces)
	0x01,	// 6. 第六个字节 0x01 表示配置描述符的标识符 (Configuration Value)
	0x00,	// 7. 第七个字节 0x00 表示该配置的描述字符串索引 (Configuration String Index)
	0xA0,	// 8. 第八个字节 0xA0 表示该配置的特性标志 (Attributes)，A0=0b10100000，bit7必须1，bit6为是否自供电，bit5为是否远程唤醒
	250,	// 9. 第九个字节 0x32 表示该配置的最大功率 (Max Power)，这里的值 0x32 表示设备使用的最大电流为 (250 * 2 mA) = 500 mA

	0x09,0x04,USBD_HID_INTERFACE,0x00,2,0x03,0x01,0x00,0x00,							// HID接口描述符,1端点
	0x09,0x21,0x11,0x01,0x00,0x01,0x22,sizeof(KeyRepDesc)&0xFF,sizeof(KeyRepDesc)>>8,	// HID类描述符
	0x07,0x05,HID_EPIN_ADDR,0x03,ENDP1_IN_SIZE,0x00,HID_FS_BINTERVAL,					// 端点描述符,IN端点1
	0x07,0x05,HID_EPOUT_ADDR,0x03,ENDP1_OUT_SIZE,0x00,HID_FS_BINTERVAL,					// 端点描述符,OUT端点1
	
	0x09,0x04,USBD_CUSTOM_HID_INTERFACE,0x00,2,0x03,0x00,0x00,0x00,						// CustomHID接口描述符,2端点
	0x09,0x21,0x10,0x01,0x21,0x01,0X22,sizeof(ComRepDesc),0x00,							// HID类描述符
	0x07,0x05,CUSTOM_HID_EPIN_ADDR,0x03,ENDP2_IN_SIZE,0x00,CUSTOM_HID_FS_BINTERVAL,		// 端点描述符,IN端点2
	0x07,0x05,CUSTOM_HID_EPOUT_ADDR,0x03,ENDP2_OUT_SIZE,0x00,CUSTOM_HID_FS_BINTERVAL,	// 端点描述符,OUT端点2
	
	0x09,0x04,USBD_RGB_HID_INTERFACE,0x00,2,0x03,0x00,0x00,0x00,				// RgbHID接口描述符,2端点
	0x09,0x21,0x10,0x01,0x21,0x01,0X22,sizeof(RgbRepDesc),0x00,					// HID类描述符
	0x07,0x05,RGB_HID_EPIN_ADDR,0x03,ENDP3_IN_SIZE,0x00,RGB_HID_FS_BINTERVAL,	// 端点描述符,IN端点3
	0x07,0x05,RGB_HID_EPOUT_ADDR,0x03,ENDP3_OUT_SIZE,0x00,RGB_HID_FS_BINTERVAL,	// 端点描述符,OUT端点3
};

/* USB速度匹配描述符 */
const uint8_t My_QueDescr[] = {0x0A, 0x06, 0x00, 0x02, 0xFF, 0x00, 0xFF, 0x40, 0x01, 0x00};

/* USB全速模式,其他速度配置描述符 */
uint8_t USB_FS_OSC_DESC[sizeof(MyCfgDescr)] = {
	0x09, 0x07, /* 其他部分通过程序复制 */
};

// 语言描述符
const uint8_t MyLangDescr[] = {0x04, 0x03, 0x09, 0x04};
// 厂家信息
const uint8_t MyManuInfo[] = {36,0x03,
	'L',0,'i',0,'g',0,'h',0,'t',0,'&',0,'E',0,'l',0,'e',0,'c',0,'t',0,'r',0,'i',0,'c',0,'i',0,'t',0,'y',0
};
// 产品信息
const uint8_t MyProdInfo[] = {24,0x03,'P',0,'r',0,'o',0,'p',0,'a',0,'n',0,'e',0,'-',0,'U',0,'S',0,'B',0};

// 序列号
uint8_t MySrNumInfo[26] = {26,0x03,'P',0,'r',0,'o',0,'p',0,'a',0,'n',0,'e',0,'-',0,'-',0,'U',0,'S',0,'B',0}; // 序列号字符串 初始化时加载

/**********************************************************/
uint8_t        DevConfig, Ready;
uint8_t        SetupReqCode;
uint16_t       SetupReqLen;
const uint8_t *pDescr;
uint8_t        Report_Value = 0x00;
uint8_t        Idle_Value = 0x00;
uint8_t        USB_SleepStatus = 0x00; /* USB睡眠状态 */

/*鼠标键盘数据*/
// uint8_t HIDMouse[4] = {0x0, 0x0, 0x0, 0x0};
// uint8_t HIDKey[8] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/******** 用户自定义分配端点RAM ****************************************/
__attribute__((aligned(4))) uint8_t EP0_Databuf[64 + 64 + 64];	// ep0(64)+ep4_out(64)+ep4_in(64)
__attribute__((aligned(4))) uint8_t EP1_Databuf[64 + 64];		// ep1_out(64)+ep1_in(64)
__attribute__((aligned(4))) uint8_t EP2_Databuf[64 + 64];		// ep2_out(64)+ep2_in(64)
__attribute__((aligned(4))) uint8_t EP3_Databuf[64 + 64];		// ep3_out(64)+ep3_in(64)

/*********************************************************************
 * @fn      USB_DevTransProcess
 *
 * @brief   USB 传输处理函数 由中断函数调用
 *
 * @return  none
 */
void USB_DevTransProcess(void)
{
	uint16_t len;
	uint8_t chtype, intflag, errflag = 0;

	intflag = R8_USB_INT_FG;
	if(intflag & RB_UIF_TRANSFER)
	{
		if((R8_USB_INT_ST & MASK_UIS_TOKEN) != MASK_UIS_TOKEN) // 非空闲
		{
			switch(R8_USB_INT_ST & (MASK_UIS_TOKEN | MASK_UIS_ENDP))
			// 分析操作令牌和端点号
			{
				case UIS_TOKEN_IN:
				{
					switch(SetupReqCode)
					{
						case USB_GET_DESCRIPTOR:
							len = SetupReqLen >= ENDP0_SIZE ? ENDP0_SIZE : SetupReqLen; // 本次传输长度
							memcpy(pEP0_DataBuf, pDescr, len);                          /* 加载上传数据 */
							SetupReqLen -= len;
							pDescr += len;
							R8_UEP0_T_LEN = len;
							R8_UEP0_CTRL ^= RB_UEP_T_TOG; // 翻转
							break;
						case USB_SET_ADDRESS:
							R8_USB_DEV_AD = (R8_USB_DEV_AD & RB_UDA_GP_BIT) | SetupReqLen;
							R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
							break;

						case USB_SET_FEATURE:
							break;

						default:
							R8_UEP0_T_LEN = 0; // 状态阶段完成中断或者是强制上传0长度数据包结束控制传输
							R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
							break;
					}
				}
				break;

				case UIS_TOKEN_OUT:
				{
					len = R8_USB_RX_LEN;
					if(SetupReqCode == 0x09)
					{
						PRINT("[%s] Num Lock\t", (pEP0_DataBuf[0] & (1<<0)) ? "*" : " ");
						PRINT("[%s] Caps Lock\t", (pEP0_DataBuf[0] & (1<<1)) ? "*" : " ");
						PRINT("[%s] Scroll Lock\n", (pEP0_DataBuf[0] & (1<<2)) ? "*" : " ");
					}
				}
				break;

				case UIS_TOKEN_OUT | 1:
				{
					if(R8_USB_INT_ST & RB_UIS_TOG_OK)
					{ // 不同步的数据包将丢弃
						R8_UEP1_CTRL ^= RB_UEP_R_TOG;
						len = R8_USB_RX_LEN;
						DevEP1_OUT_Deal(len);
					}
				}
				break;

				case UIS_TOKEN_IN | 1:
					R8_UEP1_CTRL ^= RB_UEP_T_TOG;
					R8_UEP1_CTRL = (R8_UEP1_CTRL & ~MASK_UEP_T_RES) | UEP_T_RES_NAK;
					break;

				case UIS_TOKEN_OUT | 2:
				{
					if(R8_USB_INT_ST & RB_UIS_TOG_OK)
					{ // 不同步的数据包将丢弃
						R8_UEP2_CTRL ^= RB_UEP_R_TOG;
						len = R8_USB_RX_LEN;
						DevEP2_OUT_Deal(len);
					}
				}
				break;

				case UIS_TOKEN_IN | 2:
					R8_UEP2_CTRL ^= RB_UEP_T_TOG;
					R8_UEP2_CTRL = (R8_UEP2_CTRL & ~MASK_UEP_T_RES) | UEP_T_RES_NAK;
					break;

				case UIS_TOKEN_OUT | 3:
				{
					if(R8_USB_INT_ST & RB_UIS_TOG_OK)
					{ // 不同步的数据包将丢弃
						R8_UEP3_CTRL ^= RB_UEP_R_TOG;
						len = R8_USB_RX_LEN;
						DevEP3_OUT_Deal(len);
					}
				}
				break;

				case UIS_TOKEN_IN | 3:
					R8_UEP3_CTRL ^= RB_UEP_T_TOG;
					R8_UEP3_CTRL = (R8_UEP3_CTRL & ~MASK_UEP_T_RES) | UEP_T_RES_NAK;
					break;

				case UIS_TOKEN_OUT | 4:
				{
					if(R8_USB_INT_ST & RB_UIS_TOG_OK)
					{
						R8_UEP4_CTRL ^= RB_UEP_R_TOG;
						len = R8_USB_RX_LEN;
						DevEP4_OUT_Deal(len);
					}
				}
				break;

				case UIS_TOKEN_IN | 4:
					R8_UEP4_CTRL ^= RB_UEP_T_TOG;
					R8_UEP4_CTRL = (R8_UEP4_CTRL & ~MASK_UEP_T_RES) | UEP_T_RES_NAK;
					break;

				default:
					break;
			}
			R8_USB_INT_FG = RB_UIF_TRANSFER;
		}
		if(R8_USB_INT_ST & RB_UIS_SETUP_ACT) // Setup包处理
		{
			R8_UEP0_CTRL = RB_UEP_R_TOG | RB_UEP_T_TOG | UEP_R_RES_ACK | UEP_T_RES_NAK;
			SetupReqLen = pSetupReqPak->wLength;
			SetupReqCode = pSetupReqPak->bRequest;
			chtype = pSetupReqPak->bRequestType;

			len = 0;
			errflag = 0;
			if((pSetupReqPak->bRequestType & USB_REQ_TYP_MASK) != USB_REQ_TYP_STANDARD)
			{
				/* 非标准请求 */
				/* 其它请求,如类请求，产商请求等 */
				if(pSetupReqPak->bRequestType & 0x40)
				{
					/* 厂商请求 */
				}
				else if(pSetupReqPak->bRequestType & 0x20)
				{
					switch(SetupReqCode)
					{
						case DEF_USB_SET_IDLE: /* 0x0A: SET_IDLE */
							Idle_Value = EP0_Databuf[3];
							break; // 这个一定要有

						case DEF_USB_SET_REPORT: /* 0x09: SET_REPORT */
							break;

						case DEF_USB_SET_PROTOCOL: /* 0x0B: SET_PROTOCOL */
							Report_Value = EP0_Databuf[2];
							break;

						case DEF_USB_GET_IDLE: /* 0x02: GET_IDLE */
							EP0_Databuf[0] = Idle_Value;
							len = 1;
							break;

						case DEF_USB_GET_PROTOCOL: /* 0x03: GET_PROTOCOL */
							EP0_Databuf[0] = Report_Value;
							len = 1;
							break;

						default:
							errflag = 0xFF;
					}
				}
			}
			else /* 标准请求 */
			{
				switch(SetupReqCode)
				{
					case USB_GET_DESCRIPTOR:
					{
						switch(((pSetupReqPak->wValue) >> 8))
						{
							case USB_DESCR_TYP_DEVICE:
							{
								pDescr = MyDevDescr;
								len = MyDevDescr[0];
							}
							break;

							case USB_DESCR_TYP_CONFIG:
							{
								pDescr = MyCfgDescr;
								len = MyCfgDescr[2];
							}
							break;

							case USB_DESCR_TYP_HID:
								switch((pSetupReqPak->wIndex) & 0xff)
								{
									/* 选择接口 */
									case 0:
										pDescr = (uint8_t *)(&MyCfgDescr[18]);
										len = 9;
										break;
									case 1:
										pDescr = (uint8_t *)(&MyCfgDescr[50]);
										len = 9;
										break;
									case 2:
										pDescr = (uint8_t *)(&MyCfgDescr[82]);
										len = 9;
										break;
									default:
										/* 不支持的字符串描述符 */
										errflag = 0xff;
										break;
								}
								break;

							case USB_DESCR_TYP_REPORT:
							{
								if(((pSetupReqPak->wIndex) & 0xff) == 0) // 接口0报表描述符
								{
									pDescr = KeyRepDesc; // 数据准备上传
									len = sizeof(KeyRepDesc);
								}
								else if(((pSetupReqPak->wIndex) & 0xff) == 1) // 接口1报表描述符
								{
									pDescr = ComRepDesc; // 数据准备上传
									len = sizeof(ComRepDesc);
								}
								else if(((pSetupReqPak->wIndex) & 0xff) == 2) // 接口2报表描述符
								{
									pDescr = RgbRepDesc; // 数据准备上传
									len = sizeof(RgbRepDesc);
									Ready = 1; // 如果有更多接口 该标志位应在最后一个接口配置完成后有效
								}
								else len = 0xff; // 只有3个接口 其他为错误
							}
							break;

							case USB_DESCR_TYP_STRING:
							{
								switch((pSetupReqPak->wValue) & 0xff)
								{
									case 0:
										pDescr = MyLangDescr;
										len = MyLangDescr[0];
										break;
									case 1:
										pDescr = MyManuInfo;
										len = MyManuInfo[0];
										break;
									case 2:
										pDescr = MyProdInfo;
										len = MyProdInfo[0];
										break;
									case 3:
										pDescr = MySrNumInfo;
										len = MySrNumInfo[0];
										break;
									default:
										errflag = 0xFF; // 不支持的字符串描述符
										break;
								}
							}
							break;

							case 0x06:
								pDescr = (uint8_t *)(&My_QueDescr[0]);
								len = sizeof(My_QueDescr);
								break;

							case 0x07:
								memcpy(&USB_FS_OSC_DESC[2], &MyCfgDescr[2], sizeof(MyCfgDescr) - 2);
								pDescr = (uint8_t *)(&USB_FS_OSC_DESC[0]);
								len = sizeof(USB_FS_OSC_DESC);
								break;

							default:
								errflag = 0xff;
								break;
						}
						if(SetupReqLen > len) SetupReqLen = len; // 实际需上传总长度
						len = (SetupReqLen >= ENDP0_SIZE) ? ENDP0_SIZE : SetupReqLen;
						memcpy(pEP0_DataBuf, pDescr, len);
						pDescr += len;
					}
					break;

					case USB_SET_ADDRESS:
						SetupReqLen = (pSetupReqPak->wValue) & 0xff;
						break;

					case USB_GET_CONFIGURATION:
						pEP0_DataBuf[0] = DevConfig;
						if(SetupReqLen > 1) SetupReqLen = 1;
						break;

					case USB_SET_CONFIGURATION:
						DevConfig = (pSetupReqPak->wValue) & 0xff;
						break;

					case USB_CLEAR_FEATURE:
					{
						if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_ENDP) // 端点
						{
							switch((pSetupReqPak->wIndex) & 0xff)
							{
								case 0x83:
									R8_UEP3_CTRL = (R8_UEP3_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_NAK;
									break;
								case 0x03:
									R8_UEP3_CTRL = (R8_UEP3_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_ACK;
									break;
								case 0x82:
									R8_UEP2_CTRL = (R8_UEP2_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_NAK;
									break;
								case 0x02:
									R8_UEP2_CTRL = (R8_UEP2_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_ACK;
									break;
								case 0x81:
									R8_UEP1_CTRL = (R8_UEP1_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_NAK;
									break;
								case 0x01:
									R8_UEP1_CTRL = (R8_UEP1_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_ACK;
									break;
								default:
									errflag = 0xFF; // 不支持的端点
									break;
							}
						}
						else if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_DEVICE)
						{
							if(pSetupReqPak->wValue == 1)
							{
								USB_SleepStatus &= ~0x01;
							}
						}
						else
						{
							errflag = 0xFF;
						}
					}
					break;

					case USB_SET_FEATURE:
						if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_ENDP)
						{
							/* 端点 */
							switch(pSetupReqPak->wIndex)
							{
								case 0x83:
									R8_UEP3_CTRL = (R8_UEP3_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_STALL;
									break;
								case 0x03:
									R8_UEP3_CTRL = (R8_UEP3_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_STALL;
									break;
								case 0x82:
									R8_UEP2_CTRL = (R8_UEP2_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_STALL;
									break;
								case 0x02:
									R8_UEP2_CTRL = (R8_UEP2_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_STALL;
									break;
								case 0x81:
									R8_UEP1_CTRL = (R8_UEP1_CTRL & ~(RB_UEP_T_TOG | MASK_UEP_T_RES)) | UEP_T_RES_STALL;
									break;
								case 0x01:
									R8_UEP1_CTRL = (R8_UEP1_CTRL & ~(RB_UEP_R_TOG | MASK_UEP_R_RES)) | UEP_R_RES_STALL;
									break;
								default:
									/* 不支持的端点 */
									errflag = 0xFF; // 不支持的端点
									break;
							}
						}
						else if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_DEVICE)
						{
							if(pSetupReqPak->wValue == 1)
							{
								/* 设置睡眠 */
								USB_SleepStatus |= 0x01;
							}
						}
						else
						{
							errflag = 0xFF;
						}
						break;

					case USB_GET_INTERFACE:
						pEP0_DataBuf[0] = 0x00;
						if(SetupReqLen > 1) SetupReqLen = 1;
						break;

					case USB_SET_INTERFACE:
						break;

					case USB_GET_STATUS:
						if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_ENDP)
						{
							/* 端点 */
							pEP0_DataBuf[0] = 0x00;
							switch(pSetupReqPak->wIndex)
							{
								case 0x83:
									if((R8_UEP3_CTRL & (RB_UEP_T_TOG | MASK_UEP_T_RES)) == UEP_T_RES_STALL)
									{
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								case 0x03:
									if((R8_UEP3_CTRL & (RB_UEP_R_TOG | MASK_UEP_R_RES)) == UEP_R_RES_STALL){
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								case 0x82:
									if((R8_UEP2_CTRL & (RB_UEP_T_TOG | MASK_UEP_T_RES)) == UEP_T_RES_STALL){
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								case 0x02:
									if((R8_UEP2_CTRL & (RB_UEP_R_TOG | MASK_UEP_R_RES)) == UEP_R_RES_STALL){
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								case 0x81:
									if((R8_UEP1_CTRL & (RB_UEP_T_TOG | MASK_UEP_T_RES)) == UEP_T_RES_STALL){
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								case 0x01:
									if((R8_UEP1_CTRL & (RB_UEP_R_TOG | MASK_UEP_R_RES)) == UEP_R_RES_STALL){
										pEP0_DataBuf[0] = 0x01;
									}
									break;
								default:
									break;
							}
						}
						else if((pSetupReqPak->bRequestType & USB_REQ_RECIP_MASK) == USB_REQ_RECIP_DEVICE)
						{
							pEP0_DataBuf[0] = 0x00;
							if(USB_SleepStatus){
								pEP0_DataBuf[0] = 0x02;
							}
							else{
								pEP0_DataBuf[0] = 0x00;
							}
						}
						pEP0_DataBuf[1] = 0;
						if(SetupReqLen >= 2){
							SetupReqLen = 2;
						}
						break;

					default:
						errflag = 0xff;
						break;
				}
			}
			if(errflag == 0xff) // 错误或不支持
			{
				//                  SetupReqCode = 0xFF;
				R8_UEP0_CTRL = RB_UEP_R_TOG | RB_UEP_T_TOG | UEP_R_RES_STALL | UEP_T_RES_STALL; // STALL
			}
			else
			{
				if(chtype & 0x80) // 上传
				{
					len = (SetupReqLen > ENDP0_SIZE) ? ENDP0_SIZE : SetupReqLen;
					SetupReqLen -= len;
				}
				else len = 0; // 下传
				R8_UEP0_T_LEN = len;
				R8_UEP0_CTRL = RB_UEP_R_TOG | RB_UEP_T_TOG | UEP_R_RES_ACK | UEP_T_RES_ACK; // 默认数据包是DATA1
			}

			R8_USB_INT_FG = RB_UIF_TRANSFER;
		}
	}
	else if(intflag & RB_UIF_BUS_RST)
	{
		R8_USB_DEV_AD = 0;
		R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
		R8_UEP1_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
		R8_UEP2_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
		R8_UEP3_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
		R8_USB_INT_FG = RB_UIF_BUS_RST;
	}
	else if(intflag & RB_UIF_SUSPEND)
	{
		if(R8_USB_MIS_ST & RB_UMS_SUSPEND){ // 挂起
			;
		} 
		else{ // 唤醒
			;
		} 
		R8_USB_INT_FG = RB_UIF_SUSPEND;
	}
	else
	{
		R8_USB_INT_FG = intflag;
	}
}

/*********************************************************************
 * @fn      DevHIDMouseReport
 *
 * @brief   上报鼠标数据
 *
 * @return  none
 */
// void DevHIDMouseReport(uint8_t mouse)
// {
//     HIDMouse[0] = mouse;
//     memcpy(pEP2_IN_DataBuf, HIDMouse, sizeof(HIDMouse));
//     DevEP2_IN_Deal(sizeof(HIDMouse));
// }

/*********************************************************************
 * @fn      DevHIDKeyReport
 *
 * @brief   上报键盘数据
 *
 * @return  none
 */
// void DevHIDKeyReport(uint8_t key)
// {
//     HIDKey[2] = key;
//     memcpy(pEP1_IN_DataBuf, HIDKey, sizeof(HIDKey));
//     DevEP1_IN_Deal(sizeof(HIDKey));
// }

/*********************************************************************
 * @fn      DevWakeup
 *
 * @brief   设备模式唤醒主机
 *
 * @return  none
 */
void DevWakeup(void)
{
	R16_PIN_ANALOG_IE &= ~(RB_PIN_USB_DP_PU);
	R8_UDEV_CTRL |= RB_UD_LOW_SPEED;
	mDelaymS(2);
	R8_UDEV_CTRL &= ~RB_UD_LOW_SPEED;
	R16_PIN_ANALOG_IE |= RB_PIN_USB_DP_PU;
}

/*********************************************************************
 * @fn      DebugInit
 *
 * @brief   调试初始化
 *
 * @return  none
 */
// void DebugInit(void)
// {
// 	GPIOA_SetBits(GPIO_Pin_9);
// 	GPIOA_ModeCfg(GPIO_Pin_8, GPIO_ModeIN_PU);
// 	GPIOA_ModeCfg(GPIO_Pin_9, GPIO_ModeOut_PP_5mA);
// 	UART1_DefInit();
// }

/*********************************************************************
 * @fn      USB_Init
 *
 * @brief   USB 初始化
 *
 * @return  none
 */
void USB_Init(void)
{
	pEP0_RAM_Addr = EP0_Databuf;
	pEP1_RAM_Addr = EP1_Databuf;
	pEP2_RAM_Addr = EP2_Databuf;
	pEP3_RAM_Addr = EP3_Databuf;

	USB_DeviceInit();

	PFIC_EnableIRQ(USB_IRQn);

	// while(1)
	// {
	// 	mDelaymS(1000);
	// 	//鼠标左键
	// 	DevHIDMouseReport(0x01);
	// 	mDelaymS(100);
	// 	DevHIDMouseReport(0x00);
	// 	mDelaymS(200);

	// 	//键盘按键“wch”
	// 	mDelaymS(1000);
	// 	DevHIDKeyReport(0x1A);
	// 	mDelaymS(100);
	// 	DevHIDKeyReport(0x00);
	// 	mDelaymS(200);
	// 	DevHIDKeyReport(0x06);
	// 	mDelaymS(100);
	// 	DevHIDKeyReport(0x00);
	// 	mDelaymS(200);
	// 	DevHIDKeyReport(0x0B);
	// 	mDelaymS(100);
	// 	DevHIDKeyReport(0x00);
	// }
}

/*********************************************************************
 * @fn      DevEP1_OUT_Deal
 *
 * @brief   端点1数据处理
 *
 * @return  none
 */
void DevEP1_OUT_Deal(uint8_t l)
{ /* 用户可自定义 */
	uint8_t i;

	for(i = 0; i < l; i++)
	{
		pEP1_IN_DataBuf[i] = ~pEP1_OUT_DataBuf[i];
	}
	DevEP1_IN_Deal(l);
}

/*********************************************************************
 * @fn      DevEP2_OUT_Deal
 *
 * @brief   端点2数据处理
 *
 * @return  none
 */
void DevEP2_OUT_Deal(uint8_t l)
{ /* 用户可自定义 */
	uint8_t i;

	for(i = 0; i < l; i++)
	{
		pEP2_IN_DataBuf[i] = ~pEP2_OUT_DataBuf[i];
	}
	DevEP2_IN_Deal(l);
}

/*********************************************************************
 * @fn      DevEP3_OUT_Deal
 *
 * @brief   端点3数据处理
 *
 * @return  none
 */
void DevEP3_OUT_Deal(uint8_t l)
{ /* 用户可自定义 */
	uint8_t i;

	for(i = 0; i < l; i++)
	{
		pEP3_IN_DataBuf[i] = ~pEP3_OUT_DataBuf[i];
	}
	DevEP3_IN_Deal(l);
}

/*********************************************************************
 * @fn      DevEP4_OUT_Deal
 *
 * @brief   端点4数据处理
 *
 * @return  none
 */
void DevEP4_OUT_Deal(uint8_t l)
{ /* 用户可自定义 */
	uint8_t i;

	for(i = 0; i < l; i++)
	{
		pEP4_IN_DataBuf[i] = ~pEP4_OUT_DataBuf[i];
	}
	DevEP4_IN_Deal(l);
}

/*********************************************************************
 * @fn      USB_IRQHandler
 *
 * @brief   USB中断函数
 *
 * @return  none
 */
__INTERRUPT
__HIGH_CODE
void USB_IRQHandler(void) /* USB中断服务程序,使用寄存器组1 */
{
	USB_DevTransProcess();
}
