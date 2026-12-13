/*
//功能：复古掌上俄罗斯方块游戏机源代码，包括游戏GUI，俄罗斯方块、贪吃蛇、经典赛车游戏、射击障碍物游戏
v1.0:
	2014-7-26 00:00:00	:完成有俄罗斯方块游戏基本模型;
	2014-7-28 02:12:03	:将原先临时使用的延时键盘扫描改为外部中断状态位检测键;
	2014-7-28 20:40:37	:完成俄罗斯方块分数计数及分数显示功能;
	2014-8-1 01:01:54	:将较早之前完成贪吃蛇游戏代码合并植入;
	2014-8-2 17:04:25	:整理之前的临时源码,使工程文件规范化;
	2014-8-3 23:50:49	:构建游戏选择画面基本模型,完成画面平移效果;
	2014-8-5 00:50:04	:改进LED点阵底层驱动,用软件PWM调节画面亮度;
	2014-8-7 00:53:35	:完成赛车游戏,用PWM分层扫描画面,形成游戏画面对比度;
	2014-8-8 02:16:44	:完成赛车游戏选择预览画面,并将三个游戏合并在一起;
	2014-8-12 01:47:07	:将逐行扫描改为逐点扫描,使显示亮度均匀;增加亮度调节功能;
	2014-9-9 00:32:40	:修改及优化若干细节；
v1.1:
	2014-9-18 0:57:23	:重新布局电路，修改原先不合理的地方，为制作PCB板作准备；
	2014-9-19 22:02:36	:加入游戏音效，并且可以通过软件方式开关声音；
	2014-9-21 14:59:39	:增加三位mini数码管，实时显示游戏分数，数码管共用点阵并行数据口；
	~~~~~~~~~~~忘记备注
	2014-10-20 21:30:15	:加入射击游戏,将GUI模块化，简化流程
*/

#include "config.h"
volatile uint8 __data keypad = K_NULL;	//键盘状态
volatile uint8 __data keycont = 0;		//键盘检测消抖定时器
volatile uint16 __data tms = 0;			//1ms T0定时器
volatile uint16 __data clock_ms = 0;	/* free-running 1 ms clock, wraps */
volatile uint16 __data key_time = 0;	/* clock_ms at the last button press */
__bit key_state = 0;						//按键状态

uint16 __data speeds = 0;		//游戏速度
volatile uint16 __data scores = 0;		//游戏计分
__bit Glife = 1;				//游戏生命
__bit sound_ON = 1;			//音效开关
uint8 __data duty = 80;		//PWM，默认亮度
uint8 __data DispRAM[16]={0};
static uint8 __code score_blank[16]={0};
uint8 __code bitman[8]={1,2,4,8,16,32,64,128};//用于数字序号定位0~7bit位

uint8 __code num[10][5]=		//阳码
{
	{0x7,0x5,0x5,0x5,0x7},
	{0x2,0x6,0x2,0x2,0x7},
	{0x7,0x1,0x7,0x4,0x7},
	{0x7,0x1,0x7,0x1,0x7},
	{0x5,0x5,0x7,0x1,0x1},
	{0x7,0x4,0x7,0x1,0x7},
	{0x7,0x4,0x7,0x5,0x7},
	{0x7,0x1,0x1,0x1,0x1},
	{0x7,0x5,0x7,0x5,0x7},
	{0x7,0x5,0x7,0x1,0x7}
};

/*********************PORT_INIT********************/
void Port_Init(void)
{
	P0M0 = 0Xff;
	P0M1 = 0X00;
	P1M0 = 0Xff;
	P1M1 = 0X00;
	P2M0 = 0Xff;
	P2M1 = 0X00;
	P3M0 = 0X00;
	P3M1 = 0X00;
	P4M0 = 0Xff;
	P4M1 = 0X00;
	P5M0 = 0Xff;
	P5M1 = 0X00;
}

void Init_Timer(void)
{
/******************定时器0中断设置**********************/
	AUXR |= 0x80;                   //定时器0为1T模式
    TMOD = 0x00;                    //设置定时器为模式0(16位自动重装载)
    TL0 = T1MS;                     //初始化计时值
    TH0 = T1MS >> 8;
    TR0 = 1;                        //定时器0开始计时
    ET0 = 1;                        //使能定时器0中断
	
/*****************外部中断设置*************************/	
	IT0 = 1;                    //设置INT0下降沿触发
    EX0 = 1;                    //使能外部中断INT0
	IT1 = 1;                    //设置INT1下降沿触发
    EX1 = 1;                    //使能外部中断INT1
	INT_CLKO |= 0x70;           //使能INT2,INT3,INT4(EX4 = 1,EX3 = 1,EX2 = 1
	
	EA = 1;	
}

void Array_CLR(uint8 *p)
{
	uint8 i=0;
	while(i!=16)
	{
		p[i] = 0x00;
		i++;
	}
}

void ShowScore(uint score)
{
	uint8 i;
	uint8 qx,bx,sx,gx;
	qx = score /1000;
	bx = score %1000 /100;
	sx = score %100/10;
	gx = score %10;

	Array_CLR(DispRAM);

	for(i=0;i<5;i++)
		DispRAM[8-i] = (num[sx][i]<<4) | (num[gx][i]);
	
	for(i=0;i<5;i++)
		DispRAM[14-i] = (num[qx][i]<<5) | (num[bx][i]<<1);
				
//	MatxDisp(DispRAM,duty);
}

#ifdef __SDCC
/* SDCC's crt0 copies XINIT to XISEG with MOVX @R0, using P2 as the page
 * register. On the STC15 that access does not reach internal XRAM above
 * 0xFF, so initialised XDATA variables (ucar, music_p, ...) would keep their
 * random power-up values. Copy XINIT with DPTR before crt0 continues.
 * Returning 0 keeps the rest of crt0: its own XINIT pass only writes into
 * XSEG, which the following XRAM clear zeroes. */
unsigned char __sdcc_external_startup(void) __naked
{
	__asm
	mov	r3, #s_XINIT
	mov	r4, #(s_XINIT >> 8)
	mov	r5, #s_XISEG
	mov	r6, #(s_XISEG >> 8)
	mov	r2, #l_XINIT
	mov	r7, #((l_XINIT + 255) >> 8)
	mov	a, r2
	orl	a, #(l_XINIT >> 8)
	jz	00002$
00001$:
	mov	dpl, r3
	mov	dph, r4
	clr	a
	movc	a, @a+dptr
	inc	dptr
	mov	r3, dpl
	mov	r4, dph
	mov	dpl, r5
	mov	dph, r6
	movx	@dptr, a
	inc	dptr
	mov	r5, dpl
	mov	r6, dph
	djnz	r2, 00001$
	djnz	r7, 00001$
00002$:
	mov	dpl, #0x00
	ret
	__endasm;
}
#endif

void main(void)
{
	uint8 game, record;
	__bit blink;

	Port_Init();
	Sound_Init();
	Init_Timer();
	Save_Load();
	srand(TL0);
	Splash_Show();
	while(1) 
	{
		tms = 0;
		keypad = K_NULL;//清除按键状态
		game = GUI_Main();	//进入用户游戏选择界面，返回选择的游戏
		switch (game)
		{
			case 1:	Tetris_Game();	break;
			case 2:	Snake_Game();	break;
			case 3:	RAC_Game();		break;
			case 4:	Shot_Game();	break;
			case 5:	Breakout_Game();	break;
			case 6:	Stacker_Game();	break;
			case 7:	Flappy_Game();	break;
			case 8:	Pong_Game();	break;
			case 9:	Simon_Game();	break;
			case 10:	Tron_Game();	break;
			case 11:	Reaction_Game();	break;
			case 12:	Invaders_Game();	break;
			case 13:	Frogger_Game();	break;
			case 14:	Sokoban_Game();	break;
			case 15:	Pacman_Game();	break;
		}
		Play_Music(sound_game_over);
		Flash_Screen_Clear();
		ShowScore(scores);	//将分数载入显存
		record = Record_Update(game, scores);
		if(record) Play_Music(sound_game_start);
		delayms(300);
		
		/* A new record makes the score blink. */
		keypad = K_NULL;
		while(keypad != K_UP)	//在没按下OK键时保持分数显示
		{
			blink = record && (Clock_Now() & 0x100);
			if(blink) MatxDisp(score_blank,duty);
			else MatxDisp(DispRAM,duty);
			SMG_Display(scores,duty);
		}
	}	
}

/* Timer0 interrupt routine */
/* Runs on register bank 0: it calls Sound_Tone(), whose code assumes bank 0. */
void T0_Timer_1ms_int(void) __interrupt(1)
{
	if(tms<0xfffe)	tms++;	//防止溢出
	clock_ms++;
	if(key_state){ if(!--keycont) key_state=0;}

	if(PIN_TR2)//TR2如果打开，则开始播放音效
	{
		if(!sound_cnt_time--)
		{
			TR2_OFF;
			beep = 1;
			/* music_p is NULL after a single Sound_Tone() without Play_Music(). */
			if(music_p && music_p[s_p][1])
			{
				Sound_Tone(sound_ON,music_p[s_p][0],music_p[s_p][1]);
				s_p++; //自动装载下一个音符，实现音效与游戏“同时”运行
			}
		}
	}
	if(KEY_DOWN==0 & KEY_UP==0)	IAP_CONTR=0x60;//软件复位下载程序
}

void T2_Timer_Sound_freq(void) __interrupt(12)           //中断入口
{
     beep = !beep; //蜂鸣器频率震动
}

uint8 Get_Kvuale(uint8 key_delay)//键值消抖处理，参数为灵敏度调节
{
	uint8 kvuale = K_NULL;	//返回的初始值为空值
	if(keypad != K_NULL)	//当键值不为NULL时,说明有按键按下
	{	
		if(!key_state)		//当按键状态位state为0时说明是第一次触发有效,为1时为重复触发
		{
			key_state=1;	//置1，防止重复触发
			kvuale = keypad;//获得读取键值
			keycont = key_delay;//载入消抖时间
		}
		keypad = K_NULL;	//清楚键值
	}
	return kvuale;
}
/*********外部中断按键区**********/
void exint0(void) __interrupt(0)       //INT0
{
	keypad = 0;
	key_time = clock_ms;
}
void exint1(void) __interrupt(2)       //INT1
{
	keypad = 1;
	key_time = clock_ms;
}
void exint2(void) __interrupt(10)      //INT2
{
	keypad = 2;
	key_time = clock_ms;
}
void exint3(void) __interrupt(11)      //INT3
{
	keypad = 3;
	key_time = clock_ms;
}
void exint4(void) __interrupt(16)      //INT4
{	
	keypad = 4;
	key_time = clock_ms;
}


