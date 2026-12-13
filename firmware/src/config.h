#ifndef _CONFIG_H_
#define _CONFIG_H_

#define FOSC 24000000L
#define T1MS (65536-FOSC/1000)	//1T模式
/*******************include*********************/
#include <stdlib.h>
#include "stc15f2k60s2.h"
#include "intrins.h"
#include "typedef.h"
//#include "common.h"
#include "Delay.h"

#include "Display_Drives.h"
#include "Sound_Drives.h"
#include "GUI.h"

#include "Tetris.h"
#include "snake.h"
#include "RAC.h"
#include "Shot.h"
#include "Splash.h"
#include "Common.h"
#include "Eeprom.h"
#include "Save.h"
#include "Breakout.h"
#include "Stacker.h"
#include "Flappy.h"
#include "Pong.h"
#include "Simon.h"
#include "Tron.h"
#include "Reaction.h"
#include "Invaders.h"
#include "Frogger.h"
#include "Sokoban.h"
#include "Pacman.h"
#include "Tanks.h"

/*******************PIN_CONFIG*********************/
//无源蜂鸣器
/* The CAI-268 board drives the buzzer through a PNP transistor (Q1, 8550)
 * from P3.4; the original Gamebox design connects it to P5.5.
 * Build with -DBEEP_P55 for the original wiring. Idle level is 1 (silent). */
#ifdef BEEP_P55
__sbit __at(0xCD) beep;  /* P5.5 */
#else
__sbit __at(0xB4) beep;  /* P3.4 */
#endif
/*******keyborad******/
__sbit __at(0xB2) KEY_UP;  /* P3.2 */
__sbit __at(0xB6) KEY_DOWN;  /* P3.6 */
__sbit __at(0xB0) KEY_LEFT;  /* P3.0 */
__sbit __at(0xB3) KEY_RIGHT;  /* P3.3 */
__sbit __at(0xB7) KEY_OK;  /* P3.7 */
//exint，按键各接于几号外部中断设置
#define K_UP		0
#define K_DOWN		2
#define K_RIGHT		1
#define K_LEFT		4
#define K_OK		3
#define K_NULL		255	//未触发值
/*******数码管管脚配置********/
__sbit __at(0xA3) SMG_S1;		//数码管位选  /* P2.3 */
__sbit __at(0xA5) SMG_S2;  /* P2.5 */
__sbit __at(0xC2) SMG_S3;  /* P4.2 */
__sbit __at(0xC1) SMG_A;  /* P4.1 */
__sbit __at(0xA4) SMG_B;  /* P2.4 */
__sbit __at(0xA1) SMG_C;  /* P2.1 */
__sbit __at(0xA0) SMG_D;  /* P2.0 */
__sbit __at(0xC4) SMG_E;  /* P4.4 */
__sbit __at(0xA2) SMG_F;  /* P2.2 */
__sbit __at(0x94) SMG_G;  /* P1.4 */
/*********点阵管脚配置*********/
//点阵数据口
__sbit __at(0x95) LED_D0;  /* P1.5 */
__sbit __at(0xC1) LED_D1;  /* P4.1 */
__sbit __at(0xA2) LED_D2;  /* P2.2 */
__sbit __at(0x94) LED_D3;  /* P1.4 */
__sbit __at(0xA1) LED_D4;  /* P2.1 */
__sbit __at(0xC4) LED_D5;  /* P4.4 */
__sbit __at(0xA0) LED_D6;  /* P2.0 */
__sbit __at(0xA4) LED_D7;  /* P2.4 */
//点阵行选
/* Row lines as in the factory source (vendor/factory-archive): R9-R16 drive the
 * upper module (LED1), R1-R8 the lower one (LED2), matching the CAI-268 schematic.
 * The Gitee fork swaps the two modules. */
__sbit __at(0xA6) LED_R16;  /* P2.6 */
__sbit __at(0xC5) LED_R15;  /* P4.5 */
__sbit __at(0x84) LED_R14;  /* P0.4 */
__sbit __at(0xA7) LED_R13;  /* P2.7 */
__sbit __at(0x80) LED_R12;  /* P0.0 */
__sbit __at(0x83) LED_R11;  /* P0.3 */
__sbit __at(0x81) LED_R10;  /* P0.1 */
__sbit __at(0x82) LED_R9;  /* P0.2 */
__sbit __at(0x85) LED_R8;  /* P0.5 */
__sbit __at(0x87) LED_R7;  /* P0.7 */
__sbit __at(0x93) LED_R6;  /* P1.3 */
__sbit __at(0x86) LED_R5;  /* P0.6 */
__sbit __at(0x90) LED_R4;  /* P1.0 */
__sbit __at(0x92) LED_R3;  /* P1.2 */
__sbit __at(0x91) LED_R2;  /* P1.1 */
__sbit __at(0x96) LED_R1;  /* P1.6 */
/******************通用全局变量*******************/
/* Menu: games 1..GAME_COUNT, then brightness and sound settings. */
#define GAME_COUNT		16
#define MENU_LIGHT		(GAME_COUNT+1)
#define MENU_SOUND		(GAME_COUNT+2)

#define VIEW_FPS		600		//游戏选择画面帧间隔时间
#define SMOVE_SPEED		28		//游戏选择画面画面平移速度

extern volatile uint8 __data keypad;	//键盘状态
extern volatile uint16 __data scores;	//游戏计分
extern volatile uint8 __data keycont;	//键盘检测消抖定时器
extern volatile uint16 __data tms;				//1ms T0定时器
extern uint16 __data speeds;			//游戏速度
extern uint8 __data duty;				//显示占空比
extern __bit sound_ON;				//声音开关
extern __bit Glife;					//游戏生命
extern uint8 __idata DispRAM[16];		//显示缓存区
extern uint8 __code bitman[8];		//用于数字定位
extern uint8 __code num[10][5];

void ShowScore(uint score);
//void Copier(uint8 *dat,uint8 *cpy);
uint8 Get_Kvuale(uint8 key_delay);

#endif