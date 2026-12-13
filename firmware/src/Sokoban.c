#include "config.h"

/* Sokoban: push every box onto a target. Walls are drawn dimmed (lit every
 * second refresh), boxes at full brightness, empty targets blink slowly and
 * the player blinks fast. Arrows move and push; a short OK press restarts
 * the level, holding OK for 1.5 s leaves the game. The score display shows
 * the moves in the level; the final score is the number of solved levels.
 * Levels come from tools/sokoban_levels.py (SokobanLevels.c). */

#define EXIT_HOLD_MS	1500

static uint8 walls[16], boxes[16], targets[16];
static int8 man_x, man_y;
static uint16 moves;
static uint8 frame;

static void Level_Load(uint8 level)
{
	uint8 i;
	for(i=0;i<16;i++)
	{
		walls[i] = sokoban_levels[level][i];
		boxes[i] = sokoban_levels[level][16+i];
		targets[i] = sokoban_levels[level][32+i];
	}
	man_x = (int8)(sokoban_levels[level][48] & 0x0F);
	man_y = (int8)(sokoban_levels[level][48] >> 4);
	moves = 0;
}

static uint8 Solved(void)
{
	uint8 i;
	for(i=0;i<16;i++) if(boxes[i] != targets[i]) return 0;
	return 1;
}

static void Draw(void)
{
	uint8 i;
	uint16 now = Clock_Now();
	frame++;
	for(i=0;i<16;i++)
	{
		DispRAM[i] = boxes[i];
		if(frame & 1) DispRAM[i] |= walls[i];
		if(now & 0x200) DispRAM[i] |= targets[i] & ~boxes[i];
	}
	if(now & 0x80) DispRAM[man_y] |= PIX(man_x);
	else DispRAM[man_y] &= ~PIX(man_x);
}

static void Show(void)
{
	Draw();
	MatxDisp(DispRAM,duty);
	SMG_Display(moves > 999 ? 999 : moves,duty);
}

static uint8 Is_Wall(int8 x, int8 y)
{
	if(x < 0 || x > 7 || y < 0 || y > 15) return 1;
	return (walls[y] & PIX(x)) != 0;
}

static uint8 Is_Box(int8 x, int8 y)
{
	if(x < 0 || x > 7 || y < 0 || y > 15) return 0;
	return (boxes[y] & PIX(x)) != 0;
}

static void Step(int8 dx, int8 dy)
{
	int8 nx = man_x + dx, ny = man_y + dy;
	if(Is_Wall(nx, ny)) return;
	if(Is_Box(nx, ny))
	{
		if(Is_Wall(nx + dx, ny + dy) || Is_Box(nx + dx, ny + dy))
		{
			Sound_Tone(sound_ON, 1, 2);
			return;
		}
		boxes[ny] &= ~PIX(nx);
		boxes[ny + dy] |= PIX(nx + dx);
		Sound_Tone(sound_ON, (targets[ny + dy] & PIX(nx + dx)) ? 12 : 4, 3);
	}
	else
		Sound_Tone(sound_ON, 6, 1);
	man_x = nx;
	man_y = ny;
	moves++;
}

/* Returns 1 when the player held OK to leave, 0 for a short press (restart). */
static uint8 Ok_Held(void)
{
	uint16 start = Clock_Now();
	while(!KEY_OK)
	{
		if(Clock_Elapsed(start, EXIT_HOLD_MS)) return 1;
		Show();
	}
	return 0;
}

void Sokoban_Game(void)
{
	uint8 level = 0, k, i;

	scores = 0;
	while(level < SOKOBAN_LEVELS)
	{
		Screen_Clear();
		if(level + 1 < 10) Screen_Digit(level + 1);
		else
			for(i=0;i<5;i++) DispRAM[10-i] = (num[(level+1)/10][i] << 5) | (num[(level+1)%10][i] << 1);
		Game_Wait(900);

		Level_Load(level);
		keypad = K_NULL;
		while(!Solved())
		{
			k = keypad;
			if(k != K_NULL)
			{
				keypad = K_NULL;
				if(k == K_UP) Step(0, 1);
				else if(k == K_DOWN) Step(0, -1);
				else if(k == K_LEFT) Step(-1, 0);
				else if(k == K_RIGHT) Step(1, 0);
				else if(k == K_OK)
				{
					if(Ok_Held())
					{
						Sound_Stop();
						return;
					}
					Level_Load(level);
					Sound_Tone(sound_ON, 2, 6);
				}
			}
			Show();
		}

		scores++;
		Play_Music(sound_up);
		for(i=0;i<4;i++)
		{
			Show();
			Game_Wait(150);
			Screen_Clear();
			Game_Wait(150);
		}
		level++;
	}
	Play_Music(sound_game_start);
	Game_Wait(1500);
	Sound_Stop();
}
