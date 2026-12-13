#include "config.h"

/* Pac-Man lite: eat every dot in the maze while two ghosts chase you.
 * Walls are steady and bright, dots dimmed (lit every third refresh), power
 * pellets in the corners blink slowly, ghosts blink at a medium rate and
 * Pac-Man fast. A pellet frightens the ghosts for a few seconds (they flicker
 * and wander); eating one sends it home. The arrows set the
 * direction, Pac-Man keeps moving until a wall. Three lives; a cleared maze
 * starts a faster level. */

#define LIVES			3
#define GHOSTS			2
#define PLAYER_MS		190
#define GHOST_START_MS	300
#define GHOST_LEVEL_MS	25
#define GHOST_MIN_MS	190
#define FRIGHT_MS		5000
#define FRIGHT_GHOST_MS	420
#define CHASE_PERCENT	70
#define DOT_POINTS		1
#define PELLET_POINTS	5
#define GHOST_POINTS	10
#define LEVEL_BONUS		20

enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT, DIR_NONE };

/* Maze walls in DispRAM order (row 0 at the bottom). */
static __code uint8 maze[16] =
{
	0xBD,0x00,0x66,0x42,0x18,0x42,0x5A,0x00,
	0xDB,0x00,0x5A,0x42,0x18,0x42,0x66,0x00
};
static __code uint8 pellet_init[16] =
{
	0x42,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0x81
};
static __code int8 dir_dx[4] = {0, 1, 0, -1};
static __code int8 dir_dy[4] = {1, 0, -1, 0};
/* keypad value -> direction (K_UP=0, K_RIGHT=1, K_DOWN=2, K_OK=3, K_LEFT=4) */
static __code uint8 key_dir[5] = {DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_NONE, DIR_LEFT};

static uint8 dots[16], pellets[16];
static int8 pac_x, pac_y;
static uint8 pac_dir, want_dir;
static int8 ghost_x[GHOSTS], ghost_y[GHOSTS];
static uint8 ghost_dir[GHOSTS];
static uint8 frightened;
static uint16 fright_start;
static uint8 frame;

static uint8 Open(int8 x, int8 y)
{
	if(x < 0 || x > 7 || y < 0 || y > 15) return 0;
	return (maze[y] & PIX(x)) == 0;
}

static uint8 Dots_Left(void)
{
	uint8 i;
	for(i=0;i<16;i++) if(dots[i] | pellets[i]) return 1;
	return 0;
}

static void Maze_Fill(void)
{
	uint8 i;
	for(i=0;i<16;i++)
	{
		pellets[i] = pellet_init[i];
		dots[i] = (uint8)(~maze[i] & ~pellets[i]);
	}
	/* No dots where the ghosts start. */
	dots[8] &= ~(PIX(3) | PIX(4));
}

static void Actors_Reset(void)
{
	pac_x = 3; pac_y = 1;
	pac_dir = DIR_NONE; want_dir = DIR_NONE;
	ghost_x[0] = 3; ghost_y[0] = 8; ghost_dir[0] = DIR_LEFT;
	ghost_x[1] = 4; ghost_y[1] = 8; ghost_dir[1] = DIR_RIGHT;
	frightened = 0;
}

static void Draw(uint8 show_pac)
{
	uint8 i;
	uint16 now = Clock_Now();
	frame++;
	for(i=0;i<16;i++)
	{
		DispRAM[i] = maze[i];
		if(frame % 3 == 0) DispRAM[i] |= dots[i];
		if(now & 0x200) DispRAM[i] |= pellets[i];
	}
	for(i=0;i<GHOSTS;i++)
		if(frightened ? (now & 0x20) : (now & 0x100))
			DispRAM[ghost_y[i]] |= PIX(ghost_x[i]);
	if(show_pac && (now & 0x60)) DispRAM[pac_y] |= PIX(pac_x);
}

static void Show(void)
{
	Draw(1);
	MatxDisp(DispRAM,duty);
	SMG_Display(scores > 999 ? 999 : scores,duty);
}

/* Like Game_Wait(), but redraws every refresh so the dimmed dots stay visible.
 * pac: 0 = hidden, 1 = blinking, 2 = steady. */
static void Anim_Wait(uint16 ms, uint8 pac)
{
	uint16 start = Clock_Now();
	while(!Clock_Elapsed(start, ms))
	{
		Draw(pac == 1);
		if(pac == 2) DispRAM[pac_y] |= PIX(pac_x);
		MatxDisp(DispRAM,duty);
		SMG_Display(scores > 999 ? 999 : scores,duty);
	}
}

static void Pac_Step(void)
{
	if(want_dir != DIR_NONE && Open(pac_x + dir_dx[want_dir], pac_y + dir_dy[want_dir]))
		pac_dir = want_dir;
	if(pac_dir == DIR_NONE || !Open(pac_x + dir_dx[pac_dir], pac_y + dir_dy[pac_dir]))
		return;
	pac_x += dir_dx[pac_dir];
	pac_y += dir_dy[pac_dir];
	if(dots[pac_y] & PIX(pac_x))
	{
		dots[pac_y] &= ~PIX(pac_x);
		scores += DOT_POINTS;
		Sound_Tone(sound_ON, (pac_x + pac_y) & 1 ? 10 : 8, 2);
	}
	if(pellets[pac_y] & PIX(pac_x))
	{
		pellets[pac_y] &= ~PIX(pac_x);
		scores += PELLET_POINTS;
		frightened = 1;
		fright_start = Clock_Now();
		Play_Music(sound_up);
	}
}

static uint8 Distance(int8 x, int8 y)
{
	int8 dx = x - pac_x, dy = y - pac_y;
	return (uint8)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
}

/* At each step a ghost picks an open direction other than back the way it
 * came: usually the one closest to Pac-Man (farthest when frightened),
 * sometimes a random one. */
static void Ghost_Step(uint8 g)
{
	uint8 d, best = DIR_NONE, best_dist = 0, options = 0, choice[4], dist;
	uint8 back = (uint8)((ghost_dir[g] + 2) & 3);
	for(d=0; d<4; d++)
	{
		if(d == back || !Open(ghost_x[g] + dir_dx[d], ghost_y[g] + dir_dy[d])) continue;
		choice[options++] = d;
		dist = Distance(ghost_x[g] + dir_dx[d], ghost_y[g] + dir_dy[d]);
		if(best == DIR_NONE || (frightened ? dist > best_dist : dist < best_dist))
		{
			best = d;
			best_dist = dist;
		}
	}
	if(options == 0)
	{
		/* Dead end: turn around. */
		if(!Open(ghost_x[g] + dir_dx[back], ghost_y[g] + dir_dy[back])) return;
		best = back;
	}
	else if((uint8)(rand() % 100) >= CHASE_PERCENT)
		best = choice[rand() % options];
	ghost_dir[g] = best;
	ghost_x[g] += dir_dx[best];
	ghost_y[g] += dir_dy[best];
}

/* Resolves contact between Pac-Man and the ghosts; returns 1 if Pac-Man dies. */
static uint8 Contact(void)
{
	uint8 g;
	for(g=0; g<GHOSTS; g++)
	{
		if(ghost_x[g] != pac_x || ghost_y[g] != pac_y) continue;
		if(!frightened) return 1;
		scores += GHOST_POINTS;
		Sound_Tone(sound_ON, 14, 8);
		ghost_x[g] = 3 + g;
		ghost_y[g] = 8;
	}
	return 0;
}

/* Plays until the maze is cleared (1) or Pac-Man is caught (0). */
static uint8 Play(uint16 ghost_ms)
{
	uint16 pac_last, ghost_last;
	uint8 k, g;
	int8 old_x, old_y;

	pac_last = ghost_last = Clock_Now();
	keypad = K_NULL;
	while(1)
	{
		k = keypad;
		if(k != K_NULL)
		{
			keypad = K_NULL;
			if(k < 5 && key_dir[k] != DIR_NONE) want_dir = key_dir[k];
		}
		if(frightened && Clock_Elapsed(fright_start, FRIGHT_MS)) frightened = 0;

		if(Clock_Elapsed(pac_last, PLAYER_MS))
		{
			pac_last += PLAYER_MS;
			Pac_Step();
			if(Contact()) return 0;
			if(!Dots_Left()) return 1;
		}
		if(Clock_Elapsed(ghost_last, frightened ? FRIGHT_GHOST_MS : ghost_ms))
		{
			ghost_last = Clock_Now();
			for(g=0; g<GHOSTS; g++)
			{
				old_x = ghost_x[g]; old_y = ghost_y[g];
				Ghost_Step(g);
				/* A ghost moving out of Pac-Man's cell passed through him. */
				if(old_x == pac_x && old_y == pac_y) { ghost_x[g] = pac_x; ghost_y[g] = pac_y; }
			}
			if(Contact()) return 0;
		}
		Show();
	}
}

void Pacman_Game(void)
{
	uint8 lives = LIVES, level = 0, i;
	uint16 ghost_ms;

	scores = 0;
	Maze_Fill();
	Screen_Digit(lives);
	Game_Wait(900);

	while(lives)
	{
		Actors_Reset();
		Play_Music(sound_game_start);
		Anim_Wait(1300, 2);
		ghost_ms = ((uint16)level * GHOST_LEVEL_MS + GHOST_MIN_MS < GHOST_START_MS) ? GHOST_START_MS - (uint16)level * GHOST_LEVEL_MS : GHOST_MIN_MS;
		if(Play(ghost_ms))
		{
			scores += LEVEL_BONUS;
			Play_Music(sound_game_start);
			for(i=0;i<4;i++)
			{
				Anim_Wait(200, 0);
				Screen_Clear();
				Game_Wait(200);
			}
			level++;
			Maze_Fill();
		}
		else
		{
			lives--;
			Play_Music(sound_down);
			for(i=0;i<4;i++)
			{
				Anim_Wait(150, 2);
				Anim_Wait(150, 0);
			}
			if(lives)
			{
				Screen_Digit(lives);
				Game_Wait(900);
			}
		}
	}
	Sound_Stop();
}
