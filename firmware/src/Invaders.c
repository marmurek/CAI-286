#include "config.h"

/* Space Invaders: a formation of 4x3 aliens marches sideways and steps down
 * at the edges; it speeds up as aliens are shot. The cannon on the bottom
 * rows moves with LEFT/RIGHT and fires one shot at a time with OK. Aliens
 * drop bombs; a shot can destroy a bomb. Three lives; a wave that reaches
 * the cannon ends the game. Each cleared wave starts faster. */

#define LIVES			3
#define ROWS			4
#define COLS			3
#define ALIEN_COUNT		(ROWS*COLS)
#define MARCH_START_MS	700
#define MARCH_ALIEN_MS	45	/* faster per alien shot */
#define MARCH_WAVE_MS	80
#define MARCH_MIN_MS	110
#define SHOT_MS			45
#define BOMB_MS			130
#define BOMB_DROP_MS	1100
#define BOMB_WAVE_MS	120
#define BOMB_MIN_MS		450
#define BOMB_COUNT		2
#define CANNON_FIRST_MS	150
#define CANNON_RATE_MS	70
#define WAVE_BONUS		10
#define NONE			(-1)

static uint8 alive[ROWS];		/* bit c set: alien in column c alive */
static int8 off_x, top_y, march_dir;
static uint8 alien_left, wave;
static uint8 cannon_x;
static int8 shot_x, shot_y;
static int8 bomb_x[BOMB_COUNT], bomb_y[BOMB_COUNT];
static key_repeat_t key_left, key_right;

static int8 Alien_X(uint8 c) { return off_x + (int8)(2*c); }
static int8 Alien_Y(uint8 r) { return top_y - (int8)(2*r); }

static void Wave_Start(void)
{
	uint8 r, i;
	for(r=0;r<ROWS;r++) alive[r] = (1 << COLS) - 1;
	alien_left = ALIEN_COUNT;
	off_x = 0;
	top_y = 15;
	march_dir = 1;
	shot_y = NONE;
	for(i=0;i<BOMB_COUNT;i++) bomb_y[i] = NONE;
}

static uint16 March_Period(void)
{
	uint16 faster = (uint16)(ALIEN_COUNT - alien_left) * MARCH_ALIEN_MS + (uint16)wave * MARCH_WAVE_MS;
	return (faster + MARCH_MIN_MS < MARCH_START_MS) ? MARCH_START_MS - faster : MARCH_MIN_MS;
}

static uint16 Bomb_Period(void)
{
	uint16 faster = (uint16)wave * BOMB_WAVE_MS;
	return (faster + BOMB_MIN_MS < BOMB_DROP_MS) ? BOMB_DROP_MS - faster : BOMB_MIN_MS;
}

/* Lowest row that still has a living alien, or -1. */
static int8 Lowest_Row(void)
{
	int8 r;
	for(r=ROWS-1;r>=0;r--) if(alive[r]) return r;
	return NONE;
}

static void Draw(uint8 show_cannon)
{
	uint8 r, c, i;
	Screen_Clear();
	for(r=0;r<ROWS;r++)
		for(c=0;c<COLS;c++)
			if((alive[r] & (1 << c)) && Alien_Y(r) >= 0)
				DispRAM[Alien_Y(r)] |= PIX(Alien_X(c));
	if(shot_y != NONE) DispRAM[shot_y] |= PIX(shot_x);
	for(i=0;i<BOMB_COUNT;i++)
		if(bomb_y[i] != NONE) DispRAM[bomb_y[i]] |= PIX(bomb_x[i]);
	if(show_cannon)
	{
		DispRAM[0] |= (uint8)(0xE0 >> cannon_x);
		DispRAM[1] |= PIX(cannon_x + 1);
	}
}

/* Removes an alien at (x, y) if there is one; returns 1 on a hit. */
static uint8 Hit_Alien(int8 x, int8 y)
{
	uint8 r, c;
	for(r=0;r<ROWS;r++)
	{
		if(Alien_Y(r) != y) continue;
		for(c=0;c<COLS;c++)
		{
			if((alive[r] & (1 << c)) && Alien_X(c) == x)
			{
				alive[r] &= ~(1 << c);
				alien_left--;
				scores += (uint16)(ROWS - r);
				Sound_Tone(sound_ON, 9, 3);
				return 1;
			}
		}
	}
	return 0;
}

static uint8 Hits_Cannon(int8 x, int8 y)
{
	if(y == 1) return x == (int8)cannon_x + 1;
	if(y == 0) return x >= (int8)cannon_x && x <= (int8)cannon_x + 2;
	return 0;
}

static void March(void)
{
	if((march_dir > 0 && off_x + 2*(COLS-1) >= 7) || (march_dir < 0 && off_x <= 0))
	{
		top_y--;
		march_dir = -march_dir;
	}
	else
		off_x += march_dir;
	Sound_Tone(sound_ON, 15, 3);
	if(shot_y != NONE && Hit_Alien(shot_x, shot_y)) shot_y = NONE;
}

static void Bomb_Spawn(void)
{
	uint8 i, c, r;
	for(i=0;i<BOMB_COUNT;i++) if(bomb_y[i] == NONE) break;
	if(i == BOMB_COUNT) return;
	c = (uint8)(rand() % COLS);
	for(r=ROWS; r>0; r--)
	{
		if(alive[r-1] & (1 << c))
		{
			bomb_x[i] = Alien_X(c);
			bomb_y[i] = Alien_Y(r-1) - 1;
			Sound_Tone(sound_ON, 16, 3);
			return;
		}
	}
}

/* Plays until the cannon is hit (returns 0), the wave is cleared (1) or the
 * aliens land (2). */
static uint8 Play(void)
{
	uint16 march_last, shot_last, bomb_last, drop_last;
	uint8 i;
	int8 low;

	march_last = shot_last = bomb_last = drop_last = Clock_Now();
	keypad = K_NULL;
	while(1)
	{
		if(Key_Repeat(&key_left, !KEY_LEFT, CANNON_FIRST_MS, CANNON_RATE_MS) && cannon_x > 0) cannon_x--;
		if(Key_Repeat(&key_right, !KEY_RIGHT, CANNON_FIRST_MS, CANNON_RATE_MS) && cannon_x < 5) cannon_x++;
		if(keypad == K_OK)
		{
			if(shot_y == NONE)
			{
				shot_x = (int8)cannon_x + 1;
				shot_y = 2;
				shot_last = Clock_Now();
				Sound_Tone(sound_ON, 13, 2);
			}
			keypad = K_NULL;
		}
		else if(keypad != K_NULL)
			keypad = K_NULL;

		if(shot_y != NONE && Clock_Elapsed(shot_last, SHOT_MS))
		{
			shot_last += SHOT_MS;
			shot_y++;
			if(shot_y > 15) shot_y = NONE;
			else if(Hit_Alien(shot_x, shot_y)) shot_y = NONE;
			else
				for(i=0;i<BOMB_COUNT;i++)
					if(bomb_y[i] != NONE && bomb_x[i] == shot_x && (bomb_y[i] == shot_y || bomb_y[i] == shot_y - 1))
					{
						bomb_y[i] = NONE;
						shot_y = NONE;
						scores++;
						break;
					}
			if(alien_left == 0) return 1;
		}

		if(Clock_Elapsed(march_last, March_Period()))
		{
			march_last = Clock_Now();
			March();
			if(alien_left == 0) return 1;
			low = Lowest_Row();
			if(low != NONE && Alien_Y((uint8)low) <= 1) return 2;
		}

		if(Clock_Elapsed(drop_last, Bomb_Period()))
		{
			drop_last = Clock_Now();
			Bomb_Spawn();
		}

		if(Clock_Elapsed(bomb_last, BOMB_MS))
		{
			bomb_last += BOMB_MS;
			for(i=0;i<BOMB_COUNT;i++)
			{
				if(bomb_y[i] == NONE) continue;
				bomb_y[i]--;
				if(Hits_Cannon(bomb_x[i], bomb_y[i]))
				{
					bomb_y[i] = NONE;
					return 0;
				}
				if(bomb_y[i] < 0) bomb_y[i] = NONE;
			}
		}

		Draw(1);
		Game_Show();
	}
}

void Invaders_Game(void)
{
	uint8 lives = LIVES, i, result;

	scores = 0;
	wave = 0;
	cannon_x = 2;
	key_left.held = 0;
	key_right.held = 0;
	Wave_Start();
	Screen_Digit(lives);
	Game_Wait(900);

	while(lives)
	{
		result = Play();
		if(result == 1)
		{
			scores += WAVE_BONUS;
			Play_Music(sound_up);
			Game_Wait(1000);
			wave++;
			Wave_Start();
			continue;
		}
		Play_Music(sound_down);
		for(i=0;i<4;i++)
		{
			Draw(1);
			Game_Wait(150);
			Draw(0);
			Game_Wait(150);
		}
		if(result == 2) break;
		lives--;
		if(lives)
		{
			for(i=0;i<BOMB_COUNT;i++) bomb_y[i] = NONE;
			shot_y = NONE;
			Screen_Digit(lives);
			Game_Wait(900);
		}
	}
	Sound_Stop();
}
