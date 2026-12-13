#include "config.h"

/* Tanks: the player's tank (steady) starts at the bottom; enemy tanks (blinking)
 * enter at the top corners, roam, chase the player and fire. The arrows turn
 * the tank, or move it when it already faces that way; OK fires one shell at a
 * time. Bricks (dimmed) stop tanks and shells and break when hit; two shells
 * that meet cancel out. Each wave has WAVE_TANKS enemies; a cleared wave adds a
 * bonus, rebuilds the bricks and makes the enemies faster. Three lives. */

#define LIVES			3
#define ENEMIES			2		/* on the field at once */
#define WAVE_TANKS		8
#define MOVE_FIRST_MS	180
#define MOVE_RATE_MS	150
#define SHELL_MS		55
#define ENEMY_SHELL_MS	85
#define ENEMY_START_MS	520
#define ENEMY_WAVE_MS	50
#define ENEMY_MIN_MS	260
#define SPAWN_MS		1400
#define CHASE_PERCENT	60
#define FIRE_PERCENT	10
#define RELOAD_MS		1500	/* enemy delay between shots */
#define KILL_POINTS		1
#define WAVE_BONUS		5
#define MAPS			2

enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };

typedef struct
{
	int8 x, y;		/* centre of the 3x3 box; y 0 is the bottom row */
	uint8 dir;
	uint8 alive;
} tank_t;

typedef struct
{
	int8 x, y;
	uint8 dir;
	uint8 alive;
} shell_t;

/* Index 0 is the player, 1..ENEMIES the enemies; shells use the same index. */
static tank_t tank[ENEMIES+1];
static shell_t shell[ENEMIES+1];
static uint8 bricks[16];
static uint8 wave_left, spawned;
static uint16 last_fire[ENEMIES+1];

static __code int8 dir_dx[4] = {0, 1, 0, -1};
static __code int8 dir_dy[4] = {1, 0, -1, 0};

/* Brick layouts in DispRAM order (row 0 at the bottom). The spawn corners
 * (rows 13-15, columns 0-2 and 5-7) and the player's start stay clear. */
static __code uint8 brick_map[MAPS][16] =
{
	{0x00,0x00,0x00,0x00,0x81,0x81,0x00,0x24,0x24,0x00,0x00,0x18,0x00,0x00,0x00,0x00},
	{0x00,0x00,0x00,0x00,0x42,0x00,0x18,0x18,0x00,0x81,0x81,0x00,0x24,0x00,0x00,0x00},
};

static void Bricks_Load(uint8 map)
{
	uint8 i;
	for(i=0;i<16;i++) bricks[i] = brick_map[map % MAPS][i];
}

static uint8 Brick_At(int8 x, int8 y)
{
	return (bricks[y] & PIX(x)) != 0;
}

/* 1 when (x, y) lies inside the 3x3 box of a live tank other than 'skip'. */
static uint8 Tank_At(int8 x, int8 y, uint8 skip)
{
	uint8 i;
	int8 dx, dy;
	for(i=0;i<=ENEMIES;i++)
	{
		if(i == skip || !tank[i].alive) continue;
		dx = x - tank[i].x;
		dy = y - tank[i].y;
		if(dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) return i + 1;
	}
	return 0;
}

/* 1 when a tank centred at (cx, cy) fits: inside the field, no bricks, no
 * other tank. */
static uint8 Box_Free(int8 cx, int8 cy, uint8 self)
{
	int8 x, y;
	if(cx < 1 || cx > 6 || cy < 1 || cy > 14) return 0;
	for(y = cy - 1; y <= cy + 1; y++)
		for(x = cx - 1; x <= cx + 1; x++)
			if(Brick_At(x, y) || Tank_At(x, y, self)) return 0;
	return 1;
}

static void Set_Pixel(int8 x, int8 y)
{
	if(x >= 0 && x <= 7 && y >= 0 && y <= 15) DispRAM[y] |= PIX(x);
}

/* Barrel in front, a three-pixel body across the centre, tracks behind. */
static void Tank_Draw(uint8 i)
{
	int8 cx = tank[i].x, cy = tank[i].y;
	int8 dx = dir_dx[tank[i].dir], dy = dir_dy[tank[i].dir];
	int8 px = dy, py = -dx;		/* perpendicular to the barrel */
	Set_Pixel(cx + dx, cy + dy);
	Set_Pixel(cx, cy);
	Set_Pixel(cx + px, cy + py);
	Set_Pixel(cx - px, cy - py);
	Set_Pixel(cx - dx + px, cy - dy + py);
	Set_Pixel(cx - dx - px, cy - dy - py);
}

static void Draw(void)
{
	static uint8 frame;
	uint8 i;
	uint16 now = Clock_Now();
	frame++;
	for(i=0;i<16;i++) DispRAM[i] = (frame % 3 == 0) ? bricks[i] : 0;
	for(i=0;i<=ENEMIES;i++)
	{
		if(!tank[i].alive) continue;
		/* Enemies are dark for a quarter of each 512 ms period. */
		if(i == 0 || (now & 0x180)) Tank_Draw(i);
	}
	for(i=0;i<=ENEMIES;i++)
		if(shell[i].alive) Set_Pixel(shell[i].x, shell[i].y);
}

static void Show(void)
{
	Draw();
	MatxDisp(DispRAM,duty);
	SMG_Display(scores > 999 ? 999 : scores,duty);
}

/* Refreshes the field for ms milliseconds; flash blinks the whole screen. */
static void Anim_Wait(uint16 ms, uint8 flash)
{
	uint16 start = Clock_Now();
	while(!Clock_Elapsed(start, ms))
	{
		Draw();
		if(flash && (Clock_Now() & 0x80)) Screen_Clear();
		MatxDisp(DispRAM,duty);
		SMG_Display(scores > 999 ? 999 : scores,duty);
	}
}

static void Fire(uint8 i)
{
	if(shell[i].alive) return;
	if(i != 0)
	{
		if(!Clock_Elapsed(last_fire[i], RELOAD_MS)) return;
		last_fire[i] = Clock_Now();
	}
	shell[i].dir = tank[i].dir;
	/* The shell starts in front of the barrel and resolves its first cell at
	 * once, so a target right at the muzzle is hit. */
	shell[i].x = tank[i].x + 2 * dir_dx[tank[i].dir];
	shell[i].y = tank[i].y + 2 * dir_dy[tank[i].dir];
	shell[i].alive = 1;
	if(i == 0) Sound_Tone(sound_ON, 12, 2);
}

/* Resolves what the shell hits at its current cell. Returns 1 when the
 * player's tank is hit. */
static uint8 Shell_Hit(uint8 i)
{
	int8 x = shell[i].x, y = shell[i].y;
	uint8 j, t;
	if(x < 0 || x > 7 || y < 0 || y > 15)
	{
		shell[i].alive = 0;
		return 0;
	}
	if(Brick_At(x, y))
	{
		bricks[y] &= ~PIX(x);
		shell[i].alive = 0;
		if(i == 0) Sound_Tone(sound_ON, 3, 2);
		return 0;
	}
	for(j=0;j<=ENEMIES;j++)
	{
		if(j == i || !shell[j].alive || shell[j].x != x || shell[j].y != y) continue;
		shell[i].alive = 0;
		shell[j].alive = 0;
		return 0;
	}
	t = Tank_At(x, y, i);
	if(!t) return 0;
	t--;
	shell[i].alive = 0;
	/* Enemy shells do not hurt other enemies. */
	if(i != 0 && t != 0) return 0;
	if(t == 0) return 1;
	tank[t].alive = 0;
	wave_left--;
	scores += KILL_POINTS;
	Sound_Tone(sound_ON, 14, 6);
	return 0;
}

static uint8 Shell_Step(uint8 i)
{
	if(!shell[i].alive) return 0;
	shell[i].x += dir_dx[shell[i].dir];
	shell[i].y += dir_dy[shell[i].dir];
	return Shell_Hit(i);
}

/* Turns the tank to d, or moves it one cell when it already faces d. */
static void Tank_Drive(uint8 i, uint8 d)
{
	if(tank[i].dir != d)
	{
		tank[i].dir = d;
		return;
	}
	if(Box_Free(tank[i].x + dir_dx[d], tank[i].y + dir_dy[d], i))
	{
		tank[i].x += dir_dx[d];
		tank[i].y += dir_dy[d];
	}
}

/* Faces the player and fires when lined up with it; otherwise usually steps
 * along the longer axis towards the player, sometimes in a random direction. */
static void Enemy_Step(uint8 i)
{
	int8 dx = tank[0].x - tank[i].x, dy = tank[0].y - tank[i].y;
	uint8 d;
	if(dx >= -1 && dx <= 1)
	{
		d = dy > 0 ? DIR_UP : DIR_DOWN;
		if(tank[i].dir == d) Fire(i);
		else tank[i].dir = d;
		return;
	}
	if(dy >= -1 && dy <= 1)
	{
		d = dx > 0 ? DIR_RIGHT : DIR_LEFT;
		if(tank[i].dir == d) Fire(i);
		else tank[i].dir = d;
		return;
	}
	if((uint8)(rand() % 100) < FIRE_PERCENT) Fire(i);
	if((uint8)(rand() % 100) < CHASE_PERCENT)
	{
		if((dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy)) d = dx > 0 ? DIR_RIGHT : DIR_LEFT;
		else d = dy > 0 ? DIR_UP : DIR_DOWN;
	}
	else d = (uint8)(rand() & 3);
	/* Blocked: pick a random way next time instead of pushing into the wall. */
	if(tank[i].dir == d && !Box_Free(tank[i].x + dir_dx[d], tank[i].y + dir_dy[d], i))
		d = (uint8)(rand() & 3);
	/* Enemies turn and move in one step. */
	tank[i].dir = d;
	Tank_Drive(i, d);
}

/* Brings in an enemy at a free top corner while the wave has tanks left. */
static void Spawn(void)
{
	uint8 i, alive = 0;
	int8 x;
	for(i=1;i<=ENEMIES;i++) alive += tank[i].alive;
	if(spawned >= WAVE_TANKS || alive >= ENEMIES) return;
	x = (rand() & 1) ? 1 : 6;
	if(!Box_Free(x, 14, 0xFF)) x = 7 - x;
	if(!Box_Free(x, 14, 0xFF)) return;
	for(i=1;i<=ENEMIES;i++)
	{
		if(tank[i].alive) continue;
		tank[i].x = x;
		tank[i].y = 14;
		tank[i].dir = DIR_DOWN;
		tank[i].alive = 1;
		shell[i].alive = 0;
		/* A new enemy waits one reload period before its first shot. */
		last_fire[i] = Clock_Now();
		spawned++;
		return;
	}
}

static void Player_Reset(void)
{
	uint8 i;
	tank[0].x = 3;
	tank[0].y = 1;
	tank[0].dir = DIR_UP;
	tank[0].alive = 1;
	for(i=0;i<=ENEMIES;i++) shell[i].alive = 0;
	/* Enemies on the start position go back to the queue. */
	for(i=1;i<=ENEMIES;i++)
		if(tank[i].alive && tank[i].y <= 3 && tank[i].x >= 1 && tank[i].x <= 5)
		{
			tank[i].alive = 0;
			spawned--;
		}
}

/* Plays until the wave is cleared (1) or the player is hit (0). */
static uint8 Play(uint16 enemy_ms)
{
	static key_repeat_t key[4];
	static __code uint8 key_dir[4] = {DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT};
	uint16 shell_last, enemy_shell_last, enemy_last, spawn_last;
	uint8 i, down[4];

	shell_last = enemy_shell_last = enemy_last = Clock_Now();
	spawn_last = Clock_Now() - SPAWN_MS;
	for(i=0;i<4;i++) key[i].held = 0;
	keypad = K_NULL;
	while(1)
	{
		down[0] = !KEY_UP;
		down[1] = !KEY_RIGHT;
		down[2] = !KEY_DOWN;
		down[3] = !KEY_LEFT;
		for(i=0;i<4;i++)
			if(Key_Repeat(&key[i], down[i], MOVE_FIRST_MS, MOVE_RATE_MS))
				Tank_Drive(0, key_dir[i]);
		if(keypad == K_OK) Fire(0);
		keypad = K_NULL;
		/* Resolve shells at their current cells every pass: a shell fired at
		 * point-blank range, or one a tank has just driven onto, hits at once
		 * instead of slipping through on its next step. */
		for(i=0;i<=ENEMIES;i++) if(shell[i].alive && Shell_Hit(i)) return 0;

		if(Clock_Elapsed(shell_last, SHELL_MS))
		{
			shell_last = Clock_Now();
			Shell_Step(0);
		}
		if(Clock_Elapsed(enemy_shell_last, ENEMY_SHELL_MS))
		{
			enemy_shell_last = Clock_Now();
			for(i=1;i<=ENEMIES;i++) if(Shell_Step(i)) return 0;
		}
		if(Clock_Elapsed(enemy_last, enemy_ms))
		{
			enemy_last = Clock_Now();
			for(i=1;i<=ENEMIES;i++)
				if(tank[i].alive) Enemy_Step(i);
		}
		if(Clock_Elapsed(spawn_last, SPAWN_MS))
		{
			spawn_last = Clock_Now();
			Spawn();
		}
		if(wave_left == 0) return 1;
		Show();
	}
}

void Tanks_Game(void)
{
	uint8 lives = LIVES, level = 0, i;
	uint16 enemy_ms;

	scores = 0;
	for(i=0;i<=ENEMIES;i++) tank[i].alive = 0;
	wave_left = WAVE_TANKS;
	spawned = 0;
	Bricks_Load(0);
	Player_Reset();
	Screen_Digit(lives);
	Game_Wait(900);
	Play_Music(sound_game_start);
	Anim_Wait(1000, 0);

	while(lives)
	{
		enemy_ms = ((uint16)level * ENEMY_WAVE_MS + ENEMY_MIN_MS < ENEMY_START_MS)
			? ENEMY_START_MS - (uint16)level * ENEMY_WAVE_MS : ENEMY_MIN_MS;
		if(Play(enemy_ms))
		{
			scores += WAVE_BONUS;
			Play_Music(sound_game_start);
			Anim_Wait(1200, 0);
			level++;
			wave_left = WAVE_TANKS;
			spawned = 0;
			Bricks_Load(level);
			Player_Reset();
		}
		else
		{
			lives--;
			Play_Music(sound_down);
			Anim_Wait(1200, 1);
			Player_Reset();
			if(lives)
			{
				Screen_Digit(lives);
				Game_Wait(900);
			}
		}
	}
	Sound_Stop();
}
