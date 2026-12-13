#ifndef COMMON_H
#define COMMON_H

/* Helpers shared by the games added on top of the original Gamebox set. */

#include "typedef.h"

/* Pixel mask for column x (0 = leftmost column = bit 7 of a DispRAM row). */
#define PIX(x)	((uint8)(0x80 >> (x)))

/* Landscape mode: the console is turned 90 degrees counter-clockwise, giving
 * a 16x8 screen with x 0..15 left to right and y 0..7 top to bottom. */
#define LAND_ROW(x)	(15 - (x))
#define LAND_PIX(y)	((uint8)(1 << (y)))
#define LAND_SET(x, y)	(DispRAM[LAND_ROW(x)] |= LAND_PIX(y))

typedef struct
{
	uint8 held;
	uint16 next;
} key_repeat_t;

extern volatile uint16 __data clock_ms;
extern volatile uint16 __data key_time;

/* Milliseconds since start-up; wraps every 65.5 s. */
uint16 Clock_Now(void);
/* 1 when at least period ms have passed since 'since' (wrap-safe). */
uint8 Clock_Elapsed(uint16 since, uint16 period);
/* Auto-repeat for a held button: 1 on the press, again after first_delay
 * and then every rate ms while it stays down. */
uint8 Key_Repeat(key_repeat_t *k, uint8 down, uint16 first_delay, uint16 rate);
void Screen_Clear(void);
/* One refresh of the matrix (DispRAM) and the score display. */
void Game_Show(void);
/* Refreshes the display for ms milliseconds. */
void Game_Wait(uint16 ms);
/* Puts a digit 0-9 from num[] (3x5) in the middle of the screen. */
void Screen_Digit(uint8 d);

#endif
