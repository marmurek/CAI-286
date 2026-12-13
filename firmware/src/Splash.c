#include "config.h"

/* Boot splash: a hyperspace jump (stars streaking out of the centre), then
 * "TYMEK" rising from the bottom like an opening crawl, closed by a burst
 * of expanding frames on the last note. Plays the Star Wars theme. */

#define NAME_LEN	5
#define GLYPH_H		7
#define GLYPH_PITCH	9	/* glyph height plus a two-row gap */
#define TEXT_H		(NAME_LEN*GLYPH_PITCH-2)

#define STAR_COUNT	10
#define HYPER_MS	1600
#define HYPER_FRAME_MS	30
#define CRAWL_STEP_MS	75
#define BURST_STEP_MS	45
#define MUSIC_WAIT_MS	1500

/* Star coordinates in 1/16 pixel; x across the 8 columns, y down the 16 rows. */
#define STAR_CX		(4*16)
#define STAR_CY		(8*16)
#define STAR_MAX_X	(8*16)
#define STAR_MAX_Y	(16*16)

/* 5x7 glyphs in bits 6..2 (bit 7 is the leftmost column). */
static __code uint8 name_font[NAME_LEN][GLYPH_H] =
{
	{0x7C,0x10,0x10,0x10,0x10,0x10,0x10},	/* T */
	{0x44,0x44,0x28,0x10,0x10,0x10,0x10},	/* Y */
	{0x44,0x6C,0x54,0x54,0x44,0x44,0x44},	/* M */
	{0x7C,0x40,0x40,0x78,0x40,0x40,0x7C},	/* E */
	{0x44,0x48,0x50,0x60,0x50,0x48,0x44},	/* K */
};

static int16 star_x[STAR_COUNT], star_y[STAR_COUNT];
static int16 star_vx[STAR_COUNT], star_vy[STAR_COUNT];

static void Splash_Clear(void)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = 0;
}

/* Screen row 0 is the top row, which is DispRAM[15]. */
static void Splash_Plot(int16 x, int16 y)
{
	if(x < 0 || x >= STAR_MAX_X || y < 0 || y >= STAR_MAX_Y) return;
	DispRAM[15 - (uint8)(y >> 4)] |= 0x80 >> (uint8)(x >> 4);
}

/* Refreshes the display for ms milliseconds; returns 1 when a button was pressed. */
static uint8 Splash_Wait(uint16 ms)
{
	tms = 0;
	while(tms < ms)
	{
		MatxDisp(DispRAM,duty);
		if(keypad != K_NULL) return 1;
	}
	return 0;
}

static void Star_Spawn(uint8 i)
{
	star_x[i] = STAR_CX;
	star_y[i] = STAR_CY;
	star_vx[i] = (int16)(rand() % 17) - 8;
	star_vy[i] = (int16)(rand() % 33) - 16;
	if(star_vx[i] > -3 && star_vx[i] < 3 && star_vy[i] > -3 && star_vy[i] < 3)
		star_vy[i] = (rand() & 1) ? 6 : -6;
}

static int16 Star_Accelerate(int16 v)
{
	if(v > 0) return v + v/4 + 1;
	if(v < 0) return v + v/4 - 1;
	return 0;
}

static uint8 Splash_Hyperspace(void)
{
	uint8 i, frames;
	for(i=0;i<STAR_COUNT;i++) Star_Spawn(i);
	for(frames=0; frames < HYPER_MS/HYPER_FRAME_MS; frames++)
	{
		Splash_Clear();
		for(i=0;i<STAR_COUNT;i++)
		{
			star_x[i] += star_vx[i];
			star_y[i] += star_vy[i];
			star_vx[i] = Star_Accelerate(star_vx[i]);
			star_vy[i] = Star_Accelerate(star_vy[i]);
			if(star_x[i] < 0 || star_x[i] >= STAR_MAX_X || star_y[i] < 0 || star_y[i] >= STAR_MAX_Y)
				Star_Spawn(i);
			Splash_Plot(star_x[i], star_y[i]);
			/* Second dot half a step back draws a streak for fast stars. */
			Splash_Plot(star_x[i] - star_vx[i]/2, star_y[i] - star_vy[i]/2);
		}
		if(Splash_Wait(HYPER_FRAME_MS)) return 1;
	}
	return 0;
}

static uint8 Splash_TextRow(int16 k)
{
	uint8 within;
	if(k < 0 || k >= TEXT_H) return 0;
	within = (uint8)(k % GLYPH_PITCH);
	if(within >= GLYPH_H) return 0;
	return name_font[k / GLYPH_PITCH][within];
}

static uint8 Splash_Crawl(void)
{
	int16 s;
	uint8 r;
	for(s=0; s <= TEXT_H+16; s++)
	{
		for(r=0;r<16;r++)
			DispRAM[15-r] = Splash_TextRow((int16)r + s - 16);
		if(Splash_Wait(CRAWL_STEP_MS)) return 1;
	}
	return 0;
}

/* Rectangle outlines growing from the centre; radius 8 leaves the screen. */
static uint8 Splash_Burst(void)
{
	uint8 r, row, top, bottom;
	for(r=0; r<=8; r++)
	{
		uint8 left = (r < 4) ? 3 - r : 0;
		uint8 right = (r < 4) ? 4 + r : 7;
		uint8 span = (uint8)((0xFF >> left) & (0xFF << (7 - right)));
		Splash_Clear();
		top = (r < 8) ? 7 - r : 0;
		bottom = (r < 8) ? 8 + r : 15;
		for(row=top; row<=bottom; row++)
		{
			if(row == top || row == bottom)
				DispRAM[15-row] = (r < 8) ? span : 0;
			else if(r < 4)
				DispRAM[15-row] = (0x80 >> left) | (0x80 >> right);
		}
		if(Splash_Wait(BURST_STEP_MS)) return 1;
	}
	Splash_Clear();
	return 0;
}

void Splash_Show(void)
{
	uint8 skipped;
	keypad = K_NULL;
	Play_Music(sound_star_wars);
	skipped = Splash_Hyperspace();
	if(!skipped) skipped = Splash_Crawl();
	if(!skipped) skipped = Splash_Burst();
	if(!skipped)
	{
		/* Let the last note finish. */
		tms = 0;
		while(PIN_TR2 && tms < MUSIC_WAIT_MS && keypad == K_NULL)
			MatxDisp(DispRAM,duty);
	}
	TR2_OFF;
	beep = 1;
	Splash_Clear();
	keypad = K_NULL;
}
