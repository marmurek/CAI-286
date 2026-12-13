#include "config.h"

/* 2048 on a 4x4 board. Each cell is 2x4 pixels and shows its value as a bar
 * of 'exponent' pixels filled from the bottom (2 = 1 pixel ... 256 = full
 * cell); 512 and above blink. Arrows slide all tiles; equal tiles merge and
 * add their value to the score. The game ends when no move is possible.
 * Reaching 2048 plays a fanfare and the game continues. */

#define N			4
#define WIN_EXP		11
#define BLINK_EXP	9

static uint8 cell[N][N];		/* [row][col], row 0 at the top; exponent, 0 = empty */
static uint8 won;

static void Spawn(void)
{
	uint8 free_cells = 0, pick, r, c;
	for(r=0;r<N;r++) for(c=0;c<N;c++) if(!cell[r][c]) free_cells++;
	if(!free_cells) return;
	pick = (uint8)(rand() % free_cells);
	for(r=0;r<N;r++)
		for(c=0;c<N;c++)
			if(!cell[r][c] && pick-- == 0)
			{
				cell[r][c] = ((rand() % 10) == 0) ? 2 : 1;
				return;
			}
}

static void Draw(void)
{
	uint8 r, c, e, n, row;
	uint8 blink_off = (Clock_Now() & 0x100) != 0;
	Screen_Clear();
	for(r=0;r<N;r++)
		for(c=0;c<N;c++)
		{
			e = cell[r][c];
			if(!e) continue;
			if(e >= BLINK_EXP && blink_off) continue;
			/* Fill bottom-up, two pixels per row: n-th pixel at row n/2, column n%2. */
			for(n=0; n<e && n<8; n++)
			{
				row = 15 - (r*4 + 3 - n/2);
				DispRAM[row] |= PIX(c*2 + (n & 1));
			}
		}
}

/* Slides one line of 4 exponents towards index 0; returns 1 if anything moved. */
static uint8 Slide_Line(uint8 *v)
{
	uint8 out[N] = {0, 0, 0, 0};
	uint8 i, k = 0, moved = 0, merged = 0;
	for(i=0;i<N;i++)
	{
		if(!v[i]) continue;
		if(k > 0 && !merged && out[k-1] == v[i])
		{
			out[k-1]++;
			scores += (uint16)1 << out[k-1];
			Sound_Tone(sound_ON, (out[k-1] > 14) ? 14 : out[k-1], 4);
			if(out[k-1] == WIN_EXP) won = 1;
			merged = 1;
		}
		else
		{
			out[k++] = v[i];
			merged = 0;
		}
	}
	for(i=0;i<N;i++)
	{
		if(v[i] != out[i]) moved = 1;
		v[i] = out[i];
	}
	return moved;
}

/* Applies a move; dir as keypad value. Returns 1 if the board changed. */
static uint8 Move(uint8 dir)
{
	uint8 line[N], a, i, moved = 0;
	for(a=0;a<N;a++)
	{
		for(i=0;i<N;i++)
		{
			if(dir == K_LEFT) line[i] = cell[a][i];
			else if(dir == K_RIGHT) line[i] = cell[a][N-1-i];
			else if(dir == K_UP) line[i] = cell[i][a];
			else line[i] = cell[N-1-i][a];
		}
		if(Slide_Line(line)) moved = 1;
		for(i=0;i<N;i++)
		{
			if(dir == K_LEFT) cell[a][i] = line[i];
			else if(dir == K_RIGHT) cell[a][N-1-i] = line[i];
			else if(dir == K_UP) cell[i][a] = line[i];
			else cell[N-1-i][a] = line[i];
		}
	}
	return moved;
}

static uint8 Can_Move(void)
{
	uint8 r, c;
	for(r=0;r<N;r++)
		for(c=0;c<N;c++)
		{
			if(!cell[r][c]) return 1;
			if(c+1 < N && cell[r][c] == cell[r][c+1]) return 1;
			if(r+1 < N && cell[r][c] == cell[r+1][c]) return 1;
		}
	return 0;
}

void Game2048_Game(void)
{
	uint8 r, c, k, i;
	uint16 score_before;

	scores = 0;
	won = 0;
	for(r=0;r<N;r++) for(c=0;c<N;c++) cell[r][c] = 0;
	Spawn();
	Spawn();
	keypad = K_NULL;

	while(Can_Move())
	{
		k = keypad;
		if(k != K_NULL)
		{
			keypad = K_NULL;
			if(k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT)
			{
				score_before = scores;
				if(Move(k))
				{
					if(scores == score_before) Sound_Tone(sound_ON, 3, 2);
					Spawn();
					if(won == 1)
					{
						won = 2;
						Play_Music(sound_game_start);
					}
				}
			}
		}
		Draw();
		Game_Show();
	}

	Play_Music(sound_down);
	for(i=0;i<4;i++)
	{
		Draw();
		Game_Wait(200);
		Screen_Clear();
		Game_Wait(200);
	}
	TR2_OFF;
}
