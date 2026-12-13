#include "config.h"

/* Frogger: the frog (blinking) starts on the bottom row. Rows 1-6 are a road
 * with cars (lit = danger), row 7 is safe, rows 8-13 are a river with logs
 * (lit = safe; the frog rides the log and drowns in the dark water or when
 * carried off the screen), row 14 is safe and row 15 holds four homes
 * between walls. Filling all four homes starts a faster level. Three lives. */

#define LIVES			3
#define HOME_ROW		15
#define ROAD_FIRST		1
#define ROAD_LAST		6
#define RIVER_FIRST		8
#define RIVER_LAST		13
#define HOME_WALLS		0xAA	/* walls at columns 0, 2, 4, 6 */
#define HOME_SLOTS		0x55	/* homes at columns 1, 3, 5, 7 */
#define HOME_POINTS		10
#define LEVEL_BONUS		50
#define LEVEL_SPEEDUP	8		/* each level removes 1/8 of the base period */
#define MAX_SPEEDUP		5

/* Lane patterns (16 bits wrap around; the top 8 bits are visible, bit 15 is
 * the leftmost column), direction (+1 right, -1 left) and step period. */
static __code uint16 lane_init[16] =
{
	0, 0xC0C0, 0x8420, 0xE000, 0x8888, 0xC00C, 0x9090, 0,
	0xF0F0, 0xF8F8, 0xFF0F, 0xF0F0, 0xF8F8, 0xFCF0, 0, 0
};
static __code int8 lane_dir[16] = {0, -1, 1, -1, 1, -1, 1, 0, 1, -1, 1, -1, 1, -1, 0, 0};
static __code uint16 lane_base_ms[16] =
{
	0, 420, 320, 520, 360, 280, 460, 0,
	560, 480, 640, 400, 540, 440, 0, 0
};

static uint16 lane[16];
static uint16 lane_ms[16];
static uint16 lane_last[16];
static int8 frog_x, frog_y, best_y;
static uint8 homes;
static uint8 level;

static uint8 Lane_Visible(uint8 row)
{
	return (uint8)(lane[row] >> 8);
}

static void Lanes_Reset(void)
{
	uint8 i;
	uint16 now = Clock_Now(), speedup;
	speedup = (level < MAX_SPEEDUP) ? level : MAX_SPEEDUP;
	for(i=0;i<16;i++)
	{
		lane[i] = lane_init[i];
		lane_ms[i] = lane_base_ms[i] - lane_base_ms[i] / LEVEL_SPEEDUP * speedup;
		lane_last[i] = now;
	}
}

static void Frog_Reset(void)
{
	frog_x = 3;
	frog_y = 0;
	best_y = 0;
}

static void Draw(uint8 show_frog)
{
	uint8 i;
	Screen_Clear();
	for(i=ROAD_FIRST;i<=RIVER_LAST;i++) DispRAM[i] = Lane_Visible(i);
	DispRAM[HOME_ROW] = HOME_WALLS | homes;
	if(show_frog) DispRAM[frog_y] ^= PIX(frog_x);
}

/* 1 when the frog is killed in its current position. */
static uint8 Frog_Dead(void)
{
	uint8 cell;
	if(frog_x < 0 || frog_x > 7) return 1;
	cell = Lane_Visible((uint8)frog_y) & PIX(frog_x);
	if(frog_y >= ROAD_FIRST && frog_y <= ROAD_LAST) return cell != 0;
	if(frog_y >= RIVER_FIRST && frog_y <= RIVER_LAST) return cell == 0;
	return 0;
}

static void Lanes_Step(void)
{
	uint8 i;
	for(i=ROAD_FIRST;i<=RIVER_LAST;i++)
	{
		if(lane_dir[i] == 0 || !Clock_Elapsed(lane_last[i], lane_ms[i])) continue;
		lane_last[i] += lane_ms[i];
		if(lane_dir[i] > 0)
			lane[i] = (lane[i] >> 1) | (lane[i] << 15);
		else
			lane[i] = (lane[i] << 1) | (lane[i] >> 15);
		/* A frog on a log rides along. */
		if(frog_y == (int8)i && i >= RIVER_FIRST) frog_x += lane_dir[i];
	}
}

/* Returns 0 when the frog dies, 1 when it reaches a home. */
static uint8 Trip(void)
{
	uint8 k;
	keypad = K_NULL;
	while(1)
	{
		k = keypad;
		if(k != K_NULL)
		{
			keypad = K_NULL;
			if(k == K_UP && frog_y < HOME_ROW) frog_y++;
			else if(k == K_DOWN && frog_y > 0) frog_y--;
			else if(k == K_LEFT && frog_x > 0) frog_x--;
			else if(k == K_RIGHT && frog_x < 7) frog_x++;
			if(k != K_OK) Sound_Tone(sound_ON, 6, 2);
			if(frog_y > best_y)
			{
				best_y = frog_y;
				scores++;
			}
		}

		if(frog_y == HOME_ROW)
		{
			if((HOME_SLOTS & PIX(frog_x)) && !(homes & PIX(frog_x)))
			{
				homes |= PIX(frog_x);
				return 1;
			}
			return 0;
		}

		Lanes_Step();
		if(Frog_Dead()) return 0;
		Draw((Clock_Now() & 0x80) == 0);
		Game_Show();
	}
}

void Frogger_Game(void)
{
	uint8 lives = LIVES, i;

	scores = 0;
	level = 0;
	homes = 0;
	Lanes_Reset();
	Frog_Reset();
	Screen_Digit(lives);
	Game_Wait(900);

	while(lives)
	{
		if(Trip())
		{
			scores += HOME_POINTS;
			Play_Music(sound_up);
			Draw(0);
			Game_Wait(700);
			if(homes == HOME_SLOTS)
			{
				scores += LEVEL_BONUS;
				Play_Music(sound_game_start);
				for(i=0;i<4;i++)
				{
					Screen_Clear();
					Game_Wait(150);
					Draw(0);
					Game_Wait(150);
				}
				homes = 0;
				level++;
				Lanes_Reset();
			}
		}
		else
		{
			lives--;
			Play_Music(sound_down);
			for(i=0;i<4;i++)
			{
				Draw(0);
				if(frog_x >= 0 && frog_x <= 7) DispRAM[frog_y] |= PIX(frog_x);
				Game_Wait(150);
				Draw(0);
				if(frog_x >= 0 && frog_x <= 7) DispRAM[frog_y] &= ~PIX(frog_x);
				Game_Wait(150);
			}
			if(lives)
			{
				Screen_Digit(lives);
				Game_Wait(900);
			}
		}
		Frog_Reset();
	}
	Sound_Stop();
}
