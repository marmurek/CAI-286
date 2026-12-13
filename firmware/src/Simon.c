#include "config.h"

/* Simon: the console plays a growing sequence of arrows (up, right, down,
 * left), each with its own tone; the player repeats it on the direction
 * buttons. Every completed round adds one step and plays faster. A wrong
 * button or a 3 s pause ends the game; the score is the number of rounds. */

#define MAX_STEPS		64
#define SHOW_START_MS	450
#define SHOW_STEP_MS	15
#define SHOW_MIN_MS		180
#define GAP_MS			120
#define PRESS_MS		250
#define INPUT_TIMEOUT	3000

enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT, DIR_NONE };

/* Arrow pixels for each direction: first DispRAM row and 8 row patterns
 * (DispRAM row order, bottom to top). */
static __code uint8 arrow_row[4] = {8, 4, 0, 4};
static __code uint8 arrow_bits[4][8] =
{
	{0x18,0x18,0x18,0x18,0xFF,0x7E,0x3C,0x18},	/* up: rows 8..15 */
	{0x00,0x04,0x06,0x7F,0x7F,0x06,0x04,0x00},	/* right: rows 4..11 */
	{0x18,0x3C,0x7E,0xFF,0x18,0x18,0x18,0x18},	/* down: rows 0..7 */
	{0x00,0x20,0x60,0xFE,0xFE,0x60,0x20,0x00},	/* left: rows 4..11 */
};
static __code uint8 arrow_note[4] = {12, 10, 5, 8};
static __code uint8 key_dir[5] = {DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_NONE, DIR_LEFT};

static uint8 steps[MAX_STEPS];

static void Draw_Arrow(uint8 dir)
{
	uint8 i;
	Screen_Clear();
	if(dir >= DIR_NONE) return;
	for(i=0;i<8;i++) DispRAM[arrow_row[dir] + i] |= arrow_bits[dir][i];
}

static void Flash_Arrow(uint8 dir, uint16 ms)
{
	Sound_Tone(sound_ON, arrow_note[dir], (uint8)(ms / 10));
	Draw_Arrow(dir);
	Game_Wait(ms);
	Draw_Arrow(DIR_NONE);
}

/* Waits for a direction button; returns DIR_NONE on timeout. */
static uint8 Read_Dir(void)
{
	uint16 start = Clock_Now();
	uint8 k;
	keypad = K_NULL;
	while(!Clock_Elapsed(start, INPUT_TIMEOUT))
	{
		k = keypad;
		if(k != K_NULL)
		{
			keypad = K_NULL;
			if(k < 5 && key_dir[k] != DIR_NONE) return key_dir[k];
		}
		/* Blinking centre dot: the player's turn. */
		Screen_Clear();
		if((Clock_Now() & 0x100) == 0) { DispRAM[7] = 0x18; DispRAM[8] = 0x18; }
		Game_Show();
	}
	return DIR_NONE;
}

void Simon_Game(void)
{
	uint8 len, i, dir, j;
	uint16 show_ms;

	scores = 0;
	Draw_Arrow(DIR_NONE);
	Game_Wait(600);

	for(len=1; len<=MAX_STEPS; len++)
	{
		steps[len-1] = (uint8)(rand() & 3);
		show_ms = (len * SHOW_STEP_MS + SHOW_MIN_MS < SHOW_START_MS) ? SHOW_START_MS - len * SHOW_STEP_MS : SHOW_MIN_MS;

		for(i=0;i<len;i++)
		{
			Flash_Arrow(steps[i], show_ms);
			Game_Wait(GAP_MS);
		}

		for(i=0;i<len;i++)
		{
			dir = Read_Dir();
			if(dir != steps[i])
			{
				/* Wrong or no answer: show the expected arrow. */
				Play_Music(sound_down);
				for(j=0;j<3;j++)
				{
					Draw_Arrow(steps[i]);
					Game_Wait(200);
					Draw_Arrow(DIR_NONE);
					Game_Wait(200);
				}
				Sound_Stop();
				return;
			}
			Flash_Arrow(dir, PRESS_MS);
		}

		scores = len;
		Game_Wait(700);
	}
	Play_Music(sound_game_start);
	Game_Wait(1500);
	Sound_Stop();
}
