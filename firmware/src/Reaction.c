#include "config.h"

/* Reaction test: five attempts. The attempt number is shown, then after a
 * random 1.5-4.5 s the whole screen lights up; press any button as fast as
 * possible. The time in ms goes to the score display and as a bar on the
 * matrix (more rows = faster). Pressing too early is a false start and the
 * attempt is repeated. The final score is the average time. */

#define ATTEMPTS		5
#define DELAY_MIN_MS	1500
#define DELAY_RANGE_MS	3000
#define MAX_MS			999
#define BAR_FAST_MS		150	/* full bar at or below this time */
#define BAR_STEP_MS		40	/* one row less per step above it */

static __code uint8 cross[8] = {0x81,0x42,0x24,0x18,0x18,0x24,0x42,0x81};

static void Fill(uint8 v)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = v;
}

static void Show_Bar(uint16 ms)
{
	uint8 rows, i;
	uint16 steps;
	if(ms <= BAR_FAST_MS)
		rows = 16;
	else
	{
		steps = (ms - BAR_FAST_MS) / BAR_STEP_MS;
		rows = (steps >= 16) ? 0 : (uint8)(16 - steps);
	}
	Screen_Clear();
	for(i=0;i<rows;i++) DispRAM[i] = 0x3C;
}

/* One attempt; returns the time in ms or 0 for a false start. */
static uint16 Attempt(uint8 n)
{
	uint16 start, wait, go, t;

	Screen_Digit(n);
	Sound_Tone(sound_ON, 5, 8);
	Game_Wait(700);
	Screen_Clear();
	DispRAM[7] = 0x18;
	DispRAM[8] = 0x18;

	wait = DELAY_MIN_MS + (uint16)(rand() % DELAY_RANGE_MS);
	keypad = K_NULL;
	start = Clock_Now();
	while(!Clock_Elapsed(start, wait))
	{
		if(keypad != K_NULL) return 0;
		Game_Show();
	}

	Fill(0xFF);
	Sound_Tone(sound_ON, 12, 8);
	go = Clock_Now();
	while(keypad == K_NULL)
	{
		if(Clock_Elapsed(go, MAX_MS)) break;
		MatxDisp(DispRAM,duty);
	}
	if(keypad == K_NULL) return MAX_MS;
	t = key_time - go;
	keypad = K_NULL;
	if(t == 0) t = 1;
	return (t > MAX_MS) ? MAX_MS : t;
}

void Reaction_Game(void)
{
	uint8 n, i;
	uint16 ms;
	uint32 total = 0;

	scores = 0;
	for(n=1; n<=ATTEMPTS; )
	{
		ms = Attempt(n);
		if(ms == 0)
		{
			/* False start: cross and a repeat of the same attempt. */
			Play_Music(sound_down);
			for(i=0;i<16;i++) DispRAM[i] = cross[i & 7];
			Game_Wait(1200);
			Sound_Stop();
			continue;
		}
		scores = ms;
		total += ms;
		Show_Bar(ms);
		Sound_Tone(sound_ON, (ms < 250) ? 14 : 8, 10);
		Game_Wait(1500);
		n++;
	}
	scores = (uint16)(total / ATTEMPTS);
	Screen_Clear();
	Play_Music(scores < 300 ? sound_game_start : sound_up);
	Game_Wait(1500);
	Sound_Stop();
}
