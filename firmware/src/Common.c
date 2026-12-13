#include "config.h"

uint16 Clock_Now(void)
{
	uint16 t;
	/* The 16-bit counter is updated by the Timer0 ISR; read it atomically. */
	EA = 0;
	t = clock_ms;
	EA = 1;
	return t;
}

uint8 Clock_Elapsed(uint16 since, uint16 period)
{
	return (uint16)(Clock_Now() - since) >= period;
}

uint8 Key_Repeat(key_repeat_t *k, uint8 down, uint16 first_delay, uint16 rate)
{
	uint16 now = Clock_Now();
	if(!down)
	{
		k->held = 0;
		return 0;
	}
	if(!k->held)
	{
		k->held = 1;
		k->next = now + first_delay;
		return 1;
	}
	if((int16)(now - k->next) >= 0)
	{
		k->next = now + rate;
		return 1;
	}
	return 0;
}

void Screen_Clear(void)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = 0;
}

void Game_Show(void)
{
	MatxDisp(DispRAM,duty);
	/* Three digits: larger scores (2048) show as 999 while playing. */
	SMG_Display(scores > 999 ? 999 : scores,duty);
}

void Game_Wait(uint16 ms)
{
	uint16 start = Clock_Now();
	while(!Clock_Elapsed(start, ms)) Game_Show();
}

void Screen_Digit(uint8 d)
{
	uint8 i;
	Screen_Clear();
	for(i=0;i<5;i++) DispRAM[10-i] = num[d][i] << 2;
}
