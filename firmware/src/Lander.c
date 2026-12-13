#include "config.h"

/* Lunar lander: the lander (one pixel) falls from the top. Hold OK to fire
 * the main engine (flame below the lander), LEFT/RIGHT shift it one column.
 * Both use fuel, shown on the score display during the flight. Touch down
 * on the blinking two-column pad slowly enough to land; anything else is a
 * crash. Each landing scores 10 plus half the remaining fuel and starts a
 * level with less fuel. Three lives. */

#define LIVES			3
#define TICK_MS			40
#define GRAVITY			1		/* 1/16 pixel per tick per tick */
#define THRUST			3
#define MAX_FALL		24
#define SAFE_SPEED		7		/* maximum landing speed, 1/16 pixel per tick */
#define FUEL_START		70
#define FUEL_LEVEL		6
#define FUEL_MIN		30
#define SHIFT_FUEL		2
#define SHIFT_FIRST_MS	220
#define SHIFT_RATE_MS	160
#define LAND_POINTS		10
#define MAX_GROUND		4

static uint8 ground[8];		/* ground height per column, rows 0..h-1 */
static uint8 pad_x;			/* left column of the pad */
static int8 ship_x;
static int16 ship_y, ship_vy;	/* 1/16 pixel, row 0 at the bottom */
static uint8 fuel, thrusting;
static key_repeat_t key_left, key_right;

static void Terrain_New(void)
{
	uint8 x, h;
	pad_x = (uint8)(rand() % 7);
	h = (uint8)(rand() % (MAX_GROUND + 1));
	for(x=0;x<8;x++)
	{
		/* Random walk of heights, flat under the pad. */
		if(x != pad_x + 1)
		{
			if((rand() & 1) && h < MAX_GROUND) h++;
			else if(h > 1 && (rand() & 1)) h--;
		}
		ground[x] = h;
	}
	if(ground[pad_x] == 0) ground[pad_x] = ground[pad_x+1] = 1;
	ground[pad_x+1] = ground[pad_x];
}

static void Draw(uint8 show_ship)
{
	uint8 x, r, y;
	uint8 blink = (Clock_Now() & 0x100) == 0;
	Screen_Clear();
	for(x=0;x<8;x++)
		for(r=0;r<ground[x];r++)
			DispRAM[r] |= PIX(x);
	/* The pad's top pixels blink to mark the target. */
	if(blink)
	{
		DispRAM[ground[pad_x]-1] &= ~PIX(pad_x);
		DispRAM[ground[pad_x]-1] &= ~PIX(pad_x+1);
	}
	if(!show_ship) return;
	y = (uint8)(ship_y >> 4);
	if(y <= 15) DispRAM[y] |= PIX(ship_x);
	if(thrusting && y > 0 && (Clock_Now() & 0x40)) DispRAM[y-1] |= PIX(ship_x);
}

static void Show(void)
{
	MatxDisp(DispRAM,duty);
	SMG_Display(fuel,duty);
}

/* One descent: returns 1 on a landing, 0 on a crash. */
static uint8 Descent(uint8 start_fuel)
{
	uint16 last;
	uint8 row;

	Terrain_New();
	ship_x = (int8)((pad_x + 4 + (rand() % 3)) & 7);
	ship_y = 15*16;
	ship_vy = 0;
	fuel = start_fuel;
	thrusting = 0;

	last = Clock_Now();
	while(!Clock_Elapsed(last, 900))
	{
		Draw((Clock_Now() & 0x80) == 0);
		Show();
	}

	last = Clock_Now();
	while(1)
	{
		if(fuel >= SHIFT_FUEL)
		{
			if(Key_Repeat(&key_left, !KEY_LEFT, SHIFT_FIRST_MS, SHIFT_RATE_MS) && ship_x > 0)
			{ ship_x--; fuel -= SHIFT_FUEL; }
			if(Key_Repeat(&key_right, !KEY_RIGHT, SHIFT_FIRST_MS, SHIFT_RATE_MS) && ship_x < 7)
			{ ship_x++; fuel -= SHIFT_FUEL; }
		}

		if(Clock_Elapsed(last, TICK_MS))
		{
			last += TICK_MS;
			thrusting = (!KEY_OK && fuel > 0);
			if(thrusting)
			{
				ship_vy += THRUST;
				fuel--;
				Sound_Tone(sound_ON, 15, 3);
			}
			ship_vy -= GRAVITY;
			if(ship_vy < -MAX_FALL) ship_vy = -MAX_FALL;
			if(ship_vy > MAX_FALL) ship_vy = MAX_FALL;
			ship_y += ship_vy;
			if(ship_y > 15*16) { ship_y = 15*16; ship_vy = 0; }

			row = (ship_y < 0) ? 0 : (uint8)(ship_y >> 4);
			if(row < ground[ship_x] || ship_y < 0)
			{
				/* Touchdown: rest the lander on the surface. */
				ship_y = (int16)ground[ship_x] * 16;
				thrusting = 0;
				return ((uint8)ship_x == pad_x || (uint8)ship_x == pad_x + 1) && ship_vy >= -SAFE_SPEED;
			}
		}
		Draw(1);
		Show();
	}
}

void Lander_Game(void)
{
	uint8 lives = LIVES, level = 0, i, start_fuel;

	scores = 0;
	key_left.held = 0;
	key_right.held = 0;
	Screen_Digit(lives);
	Game_Wait(900);

	while(lives)
	{
		start_fuel = (level * FUEL_LEVEL + FUEL_MIN < FUEL_START) ? FUEL_START - level * FUEL_LEVEL : FUEL_MIN;
		if(Descent(start_fuel))
		{
			scores += LAND_POINTS + fuel / 2;
			Play_Music(sound_up);
			Draw(1);
			Game_Wait(1200);
			level++;
		}
		else
		{
			lives--;
			Play_Music(sound_down);
			/* Crash: debris pattern around the impact point. */
			for(i=0;i<4;i++)
			{
				Draw(0);
				if(ship_x > 0) DispRAM[(uint8)(ship_y >> 4)] |= PIX(ship_x-1);
				if(ship_x < 7) DispRAM[(uint8)(ship_y >> 4)] |= PIX(ship_x+1);
				if((ship_y >> 4) < 15) DispRAM[(uint8)(ship_y >> 4) + 1] |= PIX(ship_x);
				Game_Wait(150);
				Draw(0);
				Game_Wait(150);
			}
			if(lives)
			{
				Screen_Digit(lives);
				Game_Wait(900);
			}
		}
	}
	TR2_OFF;
}
