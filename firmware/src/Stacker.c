#include "config.h"

/* Stacker: a row of blocks slides left and right; OK drops it onto the
 * tower and whatever overhangs the row below is cut off. The maximum width
 * drops to 2 and then 1 higher up, and every row slides faster. Reaching
 * the top scores a bonus and starts a faster round. Missing the tower
 * completely ends the game. */

#define START_WIDTH		3
#define WIDTH2_ROW		5	/* rows from here on are at most 2 wide */
#define WIDTH1_ROW		10	/* rows from here on are at most 1 wide */
#define SLIDE_START_MS	160
#define SLIDE_ROW_MS	7
#define SLIDE_ROUND_MS	20
#define SLIDE_MIN_MS	40
#define TOP_BONUS		10

static uint8 tower[16];

static uint8 Row_Mask(int8 x, uint8 width)
{
	return (uint8)((uint8)(0xFF << (8 - width)) >> x);
}

static uint8 Bit_Count(uint8 m)
{
	uint8 n = 0;
	while(m) { n += m & 1; m >>= 1; }
	return n;
}

static void Draw(uint8 row, uint8 moving)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = tower[i];
	DispRAM[row] |= moving;
}

static uint16 Slide_Period(uint8 row, uint8 round)
{
	uint16 faster = (uint16)row * SLIDE_ROW_MS + (uint16)round * SLIDE_ROUND_MS;
	return (faster + SLIDE_MIN_MS < SLIDE_START_MS) ? SLIDE_START_MS - faster : SLIDE_MIN_MS;
}

/* Slides a block of the given width on 'row' until OK; returns its mask. */
static uint8 Slide(uint8 row, uint8 width, uint8 round)
{
	int8 x = (row & 1) ? 8 - width : 0;
	int8 dx = (row & 1) ? -1 : 1;
	uint16 period = Slide_Period(row, round);
	uint16 last = Clock_Now();

	keypad = K_NULL;
	while(keypad != K_OK)
	{
		if(Clock_Elapsed(last, period))
		{
			last += period;
			if(x + dx < 0 || x + dx > 8 - (int8)width) dx = -dx;
			x += dx;
			Sound_Tone(sound_ON, 15, 1);
		}
		Draw(row, Row_Mask(x, width));
		Game_Show();
	}
	keypad = K_NULL;
	return Row_Mask(x, width);
}

/* Blinks the cut-off part of a dropped row. */
static void Show_Cut(uint8 row, uint8 kept, uint8 cut)
{
	uint8 i;
	for(i=0;i<3;i++)
	{
		Draw(row, kept | cut);
		Game_Wait(80);
		Draw(row, kept);
		Game_Wait(80);
	}
}

void Stacker_Game(void)
{
	uint8 row, width, moving, kept, i;
	uint8 round = 0;

	scores = 0;
	while(1)
	{
		for(i=0;i<16;i++) tower[i] = 0;
		width = START_WIDTH;
		for(row=0; row<16; row++)
		{
			if(row >= WIDTH1_ROW && width > 1) width = 1;
			else if(row >= WIDTH2_ROW && width > 2) width = 2;

			moving = Slide(row, width, round);
			kept = (row == 0) ? moving : (moving & tower[row-1]);

			if(!kept)
			{
				Play_Music(sound_down);
				for(i=0;i<4;i++)
				{
					Draw(row, moving);
					Game_Wait(150);
					Draw(row, 0);
					Game_Wait(150);
				}
				Sound_Stop();
				return;
			}
			if(kept != moving)
			{
				Sound_Tone(sound_ON, 2, 6);
				Show_Cut(row, kept, moving & ~kept);
			}
			else
			{
				/* Perfect placement scores double. */
				Sound_Tone(sound_ON, 8 + (row % 7), 4);
				scores++;
			}
			tower[row] = kept;
			width = Bit_Count(kept);
			scores++;
		}

		/* Top reached: celebrate and start a faster round. */
		scores += TOP_BONUS;
		Play_Music(sound_up);
		for(i=0;i<4;i++)
		{
			Screen_Clear();
			Game_Wait(120);
			Draw(15, 0);
			Game_Wait(120);
		}
		round++;
	}
}
