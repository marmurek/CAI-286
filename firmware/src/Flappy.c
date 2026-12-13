#include "config.h"

/* Flappy: landscape mode (console turned left). Any button flaps; gravity
 * pulls the bird down. Pipes with a 4-pixel gap scroll in from the right,
 * one point per pipe passed, and they speed up with the score. Touching a
 * pipe or the ground ends the game. */

#define BIRD_X			3
#define PHYS_TICK_MS	25
#define GRAVITY			1	/* 1/16 pixel per tick per tick */
#define FLAP_SPEED		(-9)
#define MAX_FALL		6
#define PIPE_COUNT		4
#define PIPE_SPACING	6
#define PIPE_GAP		4
#define SCROLL_START_MS	280
#define SCROLL_SCORE_MS	3
#define SCROLL_MIN_MS	130
#define NO_PIPE			(-1)

static int16 bird_y, bird_vy;		/* 1/16 pixel */
static int8 pipe_x[PIPE_COUNT];
static uint8 pipe_gap[PIPE_COUNT];	/* top row of the gap */

static void Pipe_New(uint8 i, int8 x)
{
	pipe_x[i] = x;
	pipe_gap[i] = (uint8)(rand() % (8 - PIPE_GAP + 1));
}

static void Draw(uint8 show_bird)
{
	uint8 i, y;
	Screen_Clear();
	for(i=0;i<PIPE_COUNT;i++)
	{
		if(pipe_x[i] < 0 || pipe_x[i] > 15) continue;
		for(y=0;y<8;y++)
			if(y < pipe_gap[i] || y >= pipe_gap[i] + PIPE_GAP)
				LAND_SET(pipe_x[i], y);
	}
	if(show_bird && bird_y >= 0) LAND_SET(BIRD_X, (uint8)(bird_y >> 4));
}

static uint8 Collides(void)
{
	uint8 i, y;
	if(bird_y >= 8*16) return 1;
	if(bird_y < 0) return 0;
	y = (uint8)(bird_y >> 4);
	for(i=0;i<PIPE_COUNT;i++)
		if(pipe_x[i] == BIRD_X && (y < pipe_gap[i] || y >= pipe_gap[i] + PIPE_GAP))
			return 1;
	return 0;
}

static uint16 Scroll_Period(void)
{
	uint16 faster = scores * SCROLL_SCORE_MS;
	return (faster + SCROLL_MIN_MS < SCROLL_START_MS) ? SCROLL_START_MS - faster : SCROLL_MIN_MS;
}

void Flappy_Game(void)
{
	uint8 i;
	uint16 phys_last, scroll_last;

	scores = 0;
	bird_y = 3*16;
	bird_vy = 0;
	for(i=0;i<PIPE_COUNT;i++) Pipe_New(i, 16 + i*PIPE_SPACING);

	/* Wait for the first flap with the bird blinking. */
	keypad = K_NULL;
	while(keypad == K_NULL)
	{
		Draw((Clock_Now() & 0x100) == 0);
		Game_Show();
	}

	phys_last = Clock_Now();
	scroll_last = phys_last;
	while(1)
	{
		if(keypad != K_NULL)
		{
			keypad = K_NULL;
			bird_vy = FLAP_SPEED;
			Sound_Tone(sound_ON, 10, 3);
		}
		if(Clock_Elapsed(phys_last, PHYS_TICK_MS))
		{
			phys_last += PHYS_TICK_MS;
			bird_vy += GRAVITY;
			if(bird_vy > MAX_FALL) bird_vy = MAX_FALL;
			bird_y += bird_vy;
			if(bird_y < 0) { bird_y = 0; bird_vy = 0; }
		}
		if(Clock_Elapsed(scroll_last, Scroll_Period()))
		{
			scroll_last = Clock_Now();
			for(i=0;i<PIPE_COUNT;i++)
			{
				pipe_x[i]--;
				if(pipe_x[i] == BIRD_X - 1)
				{
					scores++;
					Sound_Tone(sound_ON, 12, 4);
				}
				if(pipe_x[i] < 0) Pipe_New(i, pipe_x[i] + PIPE_COUNT*PIPE_SPACING);
			}
		}
		if(Collides()) break;
		Draw(1);
		Game_Show();
	}

	Play_Music(sound_down);
	for(i=0;i<4;i++)
	{
		Draw(1);
		Game_Wait(150);
		Draw(0);
		Game_Wait(150);
	}
	Sound_Stop();
}
