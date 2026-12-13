#include "config.h"

/* Tron light cycles against the CPU. Both cycles leave a solid trail; hitting
 * a wall, any trail or the other cycle loses the round. The player starts
 * at the bottom heading up and steers with the direction buttons; the
 * player's head blinks. First to WIN_ROUNDS round wins takes the match.
 * The score display shows player rounds in the first digit and CPU rounds
 * in the last. */

#define WIN_ROUNDS		3
#define STEP_START_MS	260
#define STEP_ROUND_MS	20
#define STEP_MIN_MS		150
#define LOOKAHEAD		8

enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };

static __code int8 dir_dx[4] = {0, 1, 0, -1};
static __code int8 dir_dy[4] = {1, 0, -1, 0};
/* keypad value -> direction (K_UP=0, K_RIGHT=1, K_DOWN=2, K_OK=3, K_LEFT=4) */
static __code int8 key_dir[5] = {DIR_UP, DIR_RIGHT, DIR_DOWN, -1, DIR_LEFT};

static uint8 trail[16];
static int8 px, py, pdir, cx, cy, cdir;
static uint8 player_rounds, cpu_rounds;

static uint8 Blocked(int8 x, int8 y)
{
	if(x < 0 || x > 7 || y < 0 || y > 15) return 1;
	return (trail[y] & PIX(x)) != 0;
}

/* Free cells in a straight line from (x, y) in direction d, up to LOOKAHEAD. */
static uint8 Free_Run(int8 x, int8 y, uint8 d)
{
	uint8 n = 0;
	while(n < LOOKAHEAD)
	{
		x += dir_dx[d];
		y += dir_dy[d];
		if(Blocked(x, y)) break;
		n++;
	}
	return n;
}

/* Keeps going straight while there is room, otherwise turns towards the
 * side with the longer free run; occasionally turns early at random. */
static void Cpu_Steer(void)
{
	uint8 left = (uint8)((cdir + 3) & 3), right = (uint8)((cdir + 1) & 3);
	uint8 run_s = Free_Run(cx, cy, cdir);
	uint8 run_l = Free_Run(cx, cy, left);
	uint8 run_r = Free_Run(cx, cy, right);

	if(run_s > 2 && (rand() % 12) != 0) return;
	if(run_l == 0 && run_r == 0) return;
	if(run_l > run_r || (run_l == run_r && (rand() & 1)))
	{
		if(run_l > 0 && (run_l >= run_s || run_s <= 2)) cdir = (int8)left;
	}
	else if(run_r > 0 && (run_r >= run_s || run_s <= 2))
		cdir = (int8)right;
}

static void Draw(uint8 show_player_head)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = trail[i];
	if(!show_player_head) DispRAM[py] &= ~PIX(px);
}

static void Read_Turn(void)
{
	uint8 k = keypad;
	int8 d;
	if(k == K_NULL) return;
	keypad = K_NULL;
	if(k > 4) return;
	d = key_dir[k];
	/* Reversing into the own trail is ignored. */
	if(d >= 0 && d != ((pdir + 2) & 3) && d != pdir)
	{
		pdir = d;
		Sound_Tone(sound_ON, 6, 1);
	}
}

/* Plays one round: 1 = player won, 2 = CPU won, 3 = both crashed. */
static uint8 Round(uint16 step_ms)
{
	uint8 i, player_dead, cpu_dead;
	uint16 last, start;

	for(i=0;i<16;i++) trail[i] = 0;
	px = 3; py = 1; pdir = DIR_UP;
	cx = 4; cy = 14; cdir = DIR_DOWN;
	trail[py] |= PIX(px);
	trail[cy] |= PIX(cx);

	/* Countdown: three low beeps, then a high one at the start. */
	for(i=0;i<3;i++)
	{
		Sound_Tone(sound_ON, 5, 10);
		start = Clock_Now();
		keypad = K_NULL;
		while(!Clock_Elapsed(start, 300))
		{
			Draw((Clock_Now() & 0x80) == 0);
			Game_Show();
		}
	}
	Sound_Tone(sound_ON, 12, 15);

	last = Clock_Now();
	while(1)
	{
		Read_Turn();
		if(Clock_Elapsed(last, step_ms))
		{
			last += step_ms;
			Cpu_Steer();
			px += dir_dx[pdir]; py += dir_dy[pdir];
			cx += dir_dx[cdir]; cy += dir_dy[cdir];
			player_dead = Blocked(px, py) || (px == cx && py == cy);
			cpu_dead = Blocked(cx, cy) || (px == cx && py == cy);
			if(!player_dead) trail[py] |= PIX(px);
			if(!cpu_dead) trail[cy] |= PIX(cx);
			if(player_dead || cpu_dead)
				return (player_dead && cpu_dead) ? 3 : (player_dead ? 2 : 1);
		}
		Draw((Clock_Now() & 0x40) == 0);
		Game_Show();
	}
}

void Tron_Game(void)
{
	uint8 result, i;
	uint16 step_ms;

	player_rounds = 0;
	cpu_rounds = 0;
	scores = 0;
	while(player_rounds < WIN_ROUNDS && cpu_rounds < WIN_ROUNDS)
	{
		i = player_rounds + cpu_rounds;
		step_ms = ((uint16)i * STEP_ROUND_MS + STEP_MIN_MS < STEP_START_MS) ? STEP_START_MS - (uint16)i * STEP_ROUND_MS : STEP_MIN_MS;
		result = Round(step_ms);
		if(result == 1) { player_rounds++; Play_Music(sound_up); }
		else if(result == 2) { cpu_rounds++; Play_Music(sound_down); }
		else Sound_Tone(sound_ON, 3, 40);
		scores = (uint16)player_rounds * 100 + cpu_rounds;
		for(i=0;i<4;i++)
		{
			Draw(1);
			Game_Wait(150);
			Screen_Clear();
			Game_Wait(150);
		}
	}
	if(player_rounds == WIN_ROUNDS)
	{
		Play_Music(sound_game_start);
		Game_Wait(1200);
	}
	Sound_Stop();
}
