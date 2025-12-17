
#include "BasicIO.h"


// 以下为 测试代码
#define ALK_BUTTON_NUM 	(16+1+2) // 测试代码!!!
#define CFG_E_DIR(i)	(!(i))
#define CFG_KB_DIR		1
#define ALK_U8C			const uint8_t
#define LIMIT(_X, _min, _max)   (MIN(MAX(_X, _min), _max))
#define MIN(_X, _Y)             ((_X) < (_Y) ? (_X) : (_Y))
#define MAX(_X, _Y)             ((_X) > (_Y) ? (_X) : (_Y))
#define ABS(_X)                 ((_X) > 0 ? (_X) : (-(_X)))
#define SIGN(_X)                (((_X)<0) ? (-1) : (((_X)>0) ? 1 : 0))
int16_t asValue[2];
uint8_t ecValue[2];
uint8_t keyOld[ALK_BUTTON_NUM], keyNow[ALK_BUTTON_NUM];
ALK_U8C TURN_L90[16] = {3,	7,	11,	15,
						2,	6,	10,	14,
						1,	5,	9,	13,
						0,	4,	8,	12}; // 左旋按键映射矩阵
ALK_U8C TURN_R90[16] = {12,	8,	4,	0,
						13,	9,	5,	1,
						14,	10,	6,	2,
						15,	11,	7,	3}; // 右旋按键映射矩阵

// 以上为 测试代码

// uint32_t Systime = 0;//系统时间

// uint8_t debugBuf[64];

__attribute__((aligned(4))) uint16_t adcBuf[3*ADC_REPEAT] = {0}; // ADC DMA缓存

uint8_t keyFltNum = 2; // 按键滤波参数

uint16_t batVoltage = 4200; // 电池电压(mV)

int16_t adcCalib = 0; // ADC内部偏差校正值

int16_t Adc_Set_Mid[2*3] = {//校正值
	2341,2341,	//中位值
	3145,3145,	//上限值
	1536,1536,	//下限值
};


static uint8_t keyRaw[ALK_BUTTON_NUM];		// 按键原始采样
static uint8_t keyFlt[ALK_BUTTON_NUM];		// 按键滤波结果
static uint8_t fltOld[ALK_BUTTON_NUM];		// 按键滤波用的旧值
static uint8_t fltCount[ALK_BUTTON_NUM];	// 按键滤波计数

// void ArrayInit(void){//数组初始化
// 	//srand(*(PUINT16X)(2048 - 2));//填入种子
// 	memset(KeyBrd_data + 1, 0, 21);//初始化键盘报文数组
// //	memset(debugBuf, 0, 64);
// 	memset(keyNow, 0, ALK_BUTTON_NUM);
// 	memset(keyOld, 0, ALK_BUTTON_NUM);
// 	memset(keyFlt, 0, ALK_BUTTON_NUM);
// 	memset(fltOld, 0, ALK_BUTTON_NUM);
// 	memset(fltCount, 0, ALK_BUTTON_NUM);
	
// 	//读芯片唯一ID 并填入USB序列号字符串
// 	*(PUINT32X)(MySrNumInfo + 18) = FlashReadOTPword(0x14);//17H,16H,15H,14H 高两字节为校验 不使用
// 	*(PUINT32X)(MySrNumInfo + 22) = FlashReadOTPword(0x10);//13H,12H,11H,10H
	
// 	sprintf(MySrNumInfo + 2, "%04X%04X%04X", *(PUINT16X)(MySrNumInfo + 20), 
// 				*(PUINT16X)(MySrNumInfo + 22), *(PUINT16X)(MySrNumInfo + 24));//把ID打印为12个连续字节
	
// 	for(MySrNumInfo[0] = 0; MySrNumInfo[0] < 12; MySrNumInfo[0]++){//借用MySrNumInfo[0]计数
// 		MySrNumInfo[24 - 2 * MySrNumInfo[0]] = MySrNumInfo[12 + 2 - 1 - MySrNumInfo[0]];//把连续字节间隔放置
// 		MySrNumInfo[25 - 2 * MySrNumInfo[0]] = 0;//以0间隔
// 	}
// 	MySrNumInfo[0] = 26; MySrNumInfo[1] = 0x03;//长度 类型
// }

static void GetTime(void){ // 时间获取
// 	static UINT16D THTL0_old = 0;//计时器旧值
// 	UINT16D THTL0;//计时器16位计数值
// 	UINT8D incMs;//增加的毫秒数
// 	THTL0 = (TH0 << 8) | TL0;//读取计时器
// 	if((THTL0 & 0x0F) < 6){//若疑似发生进位
// 		TR0 = STOP;//暂停定时器
// 		THTL0 = (TH0 << 8) | TL0;//重新读取计时器
// 		TR0 = START;//启动定时器
// 	}
// 	incMs = (uint16_t)(THTL0 - THTL0_old) >> 11 /*2000*/;//计算增加的毫秒数
// //	incMs = (uint16_t)(THTL0 - THTL0_old) / 2000;//计算增加的毫秒数
// 	Systime += incMs;//系统时间更新
// 	THTL0_old += (uint16_t)incMs * 2000;//计时器旧值跟进
// 	//测试结果: /2000*2000:8960  /2000<<11:9174  >>11<<11:9177  >>11*2000:8952

// 	alkSystime = Systime; // 给ALK授时
}

uint8_t EC1old = 0, EC2old = 0; // 0~3分别为A↓B0,A↓B1,A↑B0,A↑B1
uint8_t EC1val = 0, EC2val = 0; // 计数值
uint8_t EC1freq = 0, EC2freq = 0; // 倍频设置
__INTERRUPT
__HIGH_CODE
void GPIOB_IRQHandler(void){ // PB中断 用于处理EC1
	R16_PB_INT_IF = 0xFFFF; // 清除PB全部中断
	TOG_EC1; // 反转中断极性
	register uint8_t ECA = GET_EC1A, ECB = GET_EC1B; // 读引脚
	if(EC1freq){	// 若启用倍频
		if(ECA && ECB || !ECA && !ECB) EC1val++; // 逆时针(只针对开发使用的编码器 下同)
		else						   EC1val--; // 顺时针
	}else{			// 若不倍频
		register uint8_t ECnew = (ECA << 1) | ECB; // 更新记录状态
		if(/*EC1old == 0 &&*/ ECnew == 3)	   EC1val++; // 逆时针
		else if(/*EC1old == 1 &&*/ ECnew == 2) EC1val--; // 顺时针
		EC1old = ECnew; // 更新记录状态
	}
}
__INTERRUPT
__HIGH_CODE
void GPIOA_IRQHandler(void){ // PA中断 用于处理EC2
	R16_PA_INT_IF = 0xFFFF; // 清除PA全部中断
	TOG_EC2; // 反转中断极性
	register uint8_t ECA = GET_EC2A, ECB = GET_EC2B; // 读引脚
	if(EC2freq){	// 若启用倍频
		if(ECA && ECB || !ECA && !ECB) EC2val--; // 顺时针(只针对开发使用的编码器 下同)
		else						   EC2val++; // 逆时针
	}else{			// 若不倍频
		register uint8_t ECnew = (ECA << 1) | ECB; // 更新记录状态
		if(EC2old == 0 && ECnew == 3)	   EC2val--; // 顺时针
		else if(EC2old == 1 && ECnew == 2) EC2val++; // 逆时针
		EC2old = ECnew; // 更新记录状态
	}
}
static void EcRead(void){ // 旋钮读取
	ecValue[0] -= (CFG_E_DIR(0) * 2 - 1) * (int8_t)(EC1val); // 编码器计数读取
	EC1val = 0; // 编码器清零
	ecValue[1] -= (CFG_E_DIR(1) * 2 - 1) * (int8_t)(EC2val); // 编码器计数读取
	EC2val = 0; // 编码器清零
}

static void AdcRead(uint8_t ts, uint8_t ch){ // 模拟量读取
	static uint8_t adcValid[3] = {0}; // 有效采样计数
	static uint16_t adcSum[3] = {0}; // 有效采样加和
	uint8_t validNum = 0; // 有效采样个数
	int32_t sum = 0; // 和
	for(uint8_t i = 0; !ts && i < ADC_REPEAT; i++){ // 前拍 遍历本通道所有采样
		if(adcBuf[3*i + ch] > 0){ // 若采样有效
			sum += adcBuf[3*i + ch]; // 求和
			validNum++; // 计数
		}
	}
	if(validNum){ // 前拍 存在有效采样
		adcValid[ch] = validNum; // 先储存
		adcSum[ch] = sum;
	}
	else if(ts && (validNum = adcValid[ch])){ // 后拍 存在有效采样
		sum = adcSum[ch]; // 后加载
		if(ch == 0){ // 电压通道
			sum += adcCalib * validNum; // 校正内部偏差
			if(sum >= 3*512) batVoltage = (sum - 3*512*validNum) * 1050 / (512/2 * validNum); // 计算电池电压(mV)
		}
		else{ // 摇杆通道
			uint8_t i = ch - 1;
			int32_t as = sum - ANA_MID(i) * validNum; // 移到中位
			if(as < 0) as = as * 4096L / ((ANA_MID(i) - ANA_MIN(i)) * validNum); // 放大到负4096
			else as = as * 4096L / ((ANA_MAX(i) - ANA_MID(i)) * validNum); // 放大到正4096
			asValue[i] = LIMIT(as, -4096, 4096) * (3 - ch*2); // 钳位 调整方向 向右/上为正
		}
	}
}

void IoRead(uint8_t ts){ // 输入读取
	uint32_t x_word; // 读取后延后做逻辑运算 以作为电平动作延时
	Y_HIGH_ALL;
	Y_LOW(1);
	keyRaw[16] = GET_KE1;	keyRaw[17] = GET_KE2;
	keyRaw[18] = GET_KA;
	if(!ts) GetTime(); // 每次读端口前插入函数作为额外延时
	else EcRead();
	x_word = READ_X_ALL; // 读端口 此前需充分延时
	Y_HIGH(1);
	Y_LOW(2);
	keyRaw[0] = !(x_word & X1_PIN);		keyRaw[1] = !(x_word & X2_PIN);
	keyRaw[2] = !(x_word & X3_PIN);		keyRaw[3] = !(x_word & X4_PIN);
	AdcRead(ts, 0);
	x_word = READ_X_ALL; // 读端口 此前需充分延时
	Y_HIGH(2);
	Y_LOW(3);
	keyRaw[4] = !(x_word & X1_PIN);		keyRaw[5] = !(x_word & X2_PIN);
	keyRaw[6] = !(x_word & X3_PIN);		keyRaw[7] = !(x_word & X4_PIN);
	AdcRead(ts, 1);
	x_word = READ_X_ALL; // 读端口 此前需充分延时
	Y_HIGH(3);
	Y_LOW(4);
	keyRaw[8] = !(x_word & X1_PIN);		keyRaw[9] = !(x_word & X2_PIN);
	keyRaw[10] = !(x_word & X3_PIN);	keyRaw[11] = !(x_word & X4_PIN);
	AdcRead(ts, 2);
	x_word = READ_X_ALL; // 读端口 此前需充分延时
	Y_HIGH_ALL;
	keyRaw[12] = !(x_word & X1_PIN);	keyRaw[13] = !(x_word & X2_PIN);
	keyRaw[14] = !(x_word & X3_PIN);	keyRaw[15] = !(x_word & X4_PIN);


	// 测试代码!!!
	uint32_t testCycle = 65000, testPwm = 0;
	for(int i = 0; i < 16+3; i++){
		if(keyRaw[i]){PRINT("K%d ", i);
			testCycle = 65000 / (i + 1);
			testPwm = 300;
		}
	}if(testPwm)PRINT("\n");
	BUZZ_CYCLE = testCycle;
	BUZZ_DUTY = testPwm;
	// 测试代码!!!
	EC2freq = 1;
	static uint8_t EC1valOld = 0, EC2valOld = 0;
	if(EC1valOld != EC1val || EC2valOld != EC2val){
		EC1valOld = EC1val; EC2valOld = EC2val;
		PRINT("EC:%d %d\n", EC1val, EC2val);
	}
	if(ts == 1){
		PRINT("V: %d	X: %d	Y:%d\n", batVoltage, asValue[0], asValue[1]);
	}
}

void KeyDebounce(uint8_t ts){ // 按键消抖
	uint8_t i;
	for(i = 0; i < ALK_BUTTON_NUM; i++){
		if(ts == 2){//若为滤波二阶段
			if(fltCount[i]) fltCount[i]--;//若滤波计数未归零则递减
			if(fltOld[i] == keyRaw[i] && keyFlt[i] != keyRaw[i]
					&& fltCount[i] == 0){//两次相同且与之前不同且滤波计数已归零
				keyFlt[i] = keyRaw[i];//更新滤波后的值
				fltCount[i] = keyFltNum;//设置滤波计数值
			}
		}
		fltOld[i] = keyRaw[i];//更新滤波旧值
	}
}

void KeyTurn(void){ // 按键旋转映射
	memcpy(keyOld, keyNow, ALK_BUTTON_NUM); // 存储旧值
	
	if(CFG_KB_DIR == 0){ // 正常方向
		memcpy(keyNow, keyFlt, 16);
	}
	else if(CFG_KB_DIR == 1){ // 右旋90度
		for(uint8_t i = 0; i < 16; i++) keyNow[i] = keyFlt[TURN_R90[i]];
	}
	else if(CFG_KB_DIR == 2){ // 旋转180度
		for(uint8_t i = 0; i < 16; i++) keyNow[i] = keyFlt[16 - i];
	}
	else if(CFG_KB_DIR == 3){ // 左旋90度
		for(uint8_t i = 0; i < 16; i++) keyNow[i] = keyFlt[TURN_L90[i]];
	}
	memcpy(keyNow + 16, keyFlt + 16, 3); // 摇杆旋钮按键直接拷贝
}

// static UINT16C TONE_TIM[] = {//声调定时器计数值表
// 	15296,14421,13611,12864,12139,11456,10816,10197,9621,9088,8576,8107,
// 	7637,7211,6805,6421,6059,5717,	5397,5099,4821,4544,4288,4053,
// 	3819,3605,3413,3221,3029,2859,2709,2560,2411,2283,2155,2027,
// 	1920,1813,1707,1600,1515,1429,1344,1280,1195,1131,1067,1003,
// };
// static UINT8C TONE_PWM[] = {//声调PWM分频值表
// 	253,239,226,213,201,190,
// 	179,169,160,151,142,134,127,120,113,107,101,95,
// 	90,85,80,75,71,67,63,60,56,53,50,47,	45,
// };
// static UINT8C TONE_KEY[] = {29,31,33,35,255,24,26,28, 17,19,21,23,255,12,14,16,};//键位音符映射表

// UINT16D buzzTimVol = 10, TONE_TIMValue = 10000;//声调定时器计数值,延时值
// uint8_t cmdBuzzTone = 0xFF, cmdBuzzVol = 0; // 命令音符 命令音量

// void BuzzHandle(void){//蜂鸣器处理
// 	uint8_t i;//循环变量
// 	uint8_t count = 0, effective = 0xFF;//按下按键计数,有效按键
// 	uint8_t buzzTone = 0xFF, buzzToneOld = 0xFF; // 音符
// 	int8_t buzzVol = 1, buzzVolOld = 1; // 音量

// 	cmdBuzzTone = 0xFF; // 清除命令音符
	
// 	while((!keyOld[18] || keyNow[18]) && (!keyOld[17] || keyNow[17]) && (!keyOld[16] || keyNow[16])){//摇杆或旋钮的释放沿退出
// 		WDOG_COUNT = 0;//清零看门狗计数
// 		KeyRead();//读取按键
// 		KeyFilter(1);//滤波一阶段
// 		KeyRead();//再次读取按键
// 		KeyFilter(2);//滤波二阶段
// 		KeyTurn();//按键旋转映射
		
// 		buzzVol += EC1val;//编码器1调节音量
// 		EC1val = EC2val = 0;
// 		if(buzzVol < 1){//最小音量
// 			PWM_R = 255;//红灯指示
// 			buzzVol = 1;
// 			mDelaymS(2);
// 			PWM_R = 0;
// 		}
// 		else if(buzzVol > 10){//最大音量
// 			PWM_G = 255;//绿灯指示
// 			buzzVol = 10;
// 			mDelaymS(2);
// 			PWM_G = 0;
// 		}
		
// 		count = 0;
// 		for(i = 0; i < 16; i++){
// 			if(i == 4 || i == 12) continue;//跳过跳八度键和升半音键
// 			if(keyNow[i] && !keyOld[i]) effective = i;//按下沿开始发音
// 			if(keyNow[i]) count++;//按下按键计数
// 		}
// 		if(count == 0) effective = 0xFF;//全部发音键释放后空置有效按键

// 		if(effective != 0xFF){//若有有效按键
// 			if(!keyNow[effective]){//若此键已被释放
// 				for(i = 0; i < 16; i++){//重新扫描
// 					if(i == 4 || i == 12) continue;//跳过跳八度键和升半音键
// 					if(keyNow[i]) effective = i;//按下即发音
// 				}
// 			}
// 			buzzTone = TONE_KEY[effective] + keyNow[12];//从查找表并结合黑键计算音符
// 			if(keyNow[4] && effective < 8) buzzTone += 12;//上半部升八度
// 			else if(keyNow[4]) buzzTone -= 12;//下半部降八度
// 		}
// 		else buzzTone = 0xFF;//清空音符

// 		if(cmdBuzzTone <= 48){ // 若有命令音符
// 			buzzTone = cmdBuzzTone; // 使用命令音符
// 			buzzVol = cmdBuzzVol; // 使用命令音量
// 		}

// 		if(buzzToneOld == buzzTone && buzzVolOld == buzzVol) continue; // 若音符音量未改变则跳过
// 		if(buzzTone < 18){//低频由定时器实现
// 			TONE_TIMValue = TONE_TIM[buzzTone];
// 			buzzTimVol = (((uint32_t)TONE_TIMValue * buzzVol) >> 8) / 3;
// 			PWM_SEL_CHANNEL(PWM_CH0, Disable);//PWM0输出失能
// 			ET0 = 1;//定时器0中断使能
// 		}
// 		else if(buzzTone <= 48){//高频由PWM实现
// 			SetPWMClkDiv(TONE_PWM[buzzTone - 18]);//PWM时钟分频配置
// 			BUZZ_PWM = buzzVol;
// 			ET0 = 0;//定时器0中断失能
// 			PWM_SEL_CHANNEL(PWM_CH0, Enable);//PWM0输出使能
// 		}
// 		else{//停止发音
// 			ET0 = BUZZ_PWM = 0;//关定时器中断及清零PWM占空比
// 			PWM_SEL_CHANNEL(PWM_CH0, Disable);//PWM0输出失能
// 		}
// 		buzzToneOld = buzzTone; // 记录音符
// 		buzzVolOld = buzzVol; // 记录音量
// 	}
// 	ET0 = BUZZ_PWM = 0; // 关定时器中断及清零PWM占空比
// 	PWM_SEL_CHANNEL(PWM_CH0, Enable); // PWM0输出使能 供摩尔斯码使用
// 	SetPWMClkDiv(32); // 恢复原PWM时钟分频
// 	asyncFlag = 0; // 清除标志 防止蜂鸣器模式期间意外打入异步需求
// }

// static void MorseBuzz(void){ // 摩尔斯码蜂鸣器控制
// 	if(morse_key & 0x02){ // 划
// 		SetPWMClkDiv(FREQ_SYS / 256 / 781);
// 		BUZZ_PWM = morse_vol;
// 	}
// 	else if(morse_key & 0x05){ // 点 按
// 		SetPWMClkDiv(FREQ_SYS / 256 / 700);
// 		BUZZ_PWM = morse_vol;
// 	}
// 	else BUZZ_PWM = 0;
	
// 	morse_key = 0; // 清除按键记录
// }

// //时间监测结果	单位0.5us	版本V1.0.1.35
// //GetTime()		13~14
// //AdcRead()		13~14
// //keyRead()		23~24
// //KeyFilter(1)	69~70
// //KeyFilter(2)	156~161
// //KeyTurn()		133~134
// //WsWrite16()	2142~2462(全0~全255)
// //FillReport()	909~991~1700(空~常态~全按)
// //SysRGB()		96~112~140(空~常态~切换)
// //KeyRGB(0)		1880~2308~3756~5426~10586(空~定色~流水~呼吸~变色)
// UINT16D tickStart = 0, tickEnd = 0, tickDif = 0; // 时间监测

// static void PrintTest(void){ // 打印输出
// 	static uint32_t printTime = 0;
// 	if(Systime - printTime >= 1000/* && tickDif > 100*/){ // 周期1000ms
// 		printTime += 1000;
// //		memset(debugBuf, ' ', 64);
		
// //		sprintf(debugBuf, "%u", tickDif); // 时间监测打印
		
// 		Enp2IntIn(debugBuf, 64); // 端点2打印输出
// 	}
// //	mDelaymS(10);
// }

void MultiFunc(void){ // 功能集合函数
	// PrintTest(); // 测试代码
	KeyTurn(); // 按键旋转映射
	
// 	if(FillReport() == 1){ // 报文填写 若返回蜂鸣器模式
// 		ClearKeyRGB(); // 清除键盘RGB
// 		WsWrite16(); // 灯写入
// 		BuzzHandle(); // 蜂鸣器处理
// 	}
// 	MorseBuzz(); // 摩斯码蜂鸣器控制
	
// 	SysRGB(); // 系统RGB控制
// 	PWM_R = FrameRaw[ALK_KEY_NUM*3 + 0]; // 系统RGB输出
// 	PWM_G = FrameRaw[ALK_KEY_NUM*3 + 1];
// 	PWM_B = FrameRaw[ALK_KEY_NUM*3 + 2];

// 	// TICK_START(TICK_SOURSE);
// 	KeyRGB(0); // 键盘RGB控制
// 	RgbMap(); // 键盘RGB映射
// 	// TICK_END_TH(TICK_SOURSE, 100);
// //	if(WakeUpEnFlag & 1) PWM_R = 100;
// //	else PWM_R = 0;
// //	if(WakeUpEnFlag & 2) PWM_G = 100;
// //	else PWM_G = 0;
}












