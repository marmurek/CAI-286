#include "config.h"

/* Pong against the CPU: the player's paddle is on the bottom row, the CPU's
 * on the top row. First to WIN_POINTS wins. The score display shows the
 * player's points in the first digit and the CPU's in the last one. The
 * ball speeds up with every return; the CPU gets quicker as the player
 * scores. */

#define WIN_POINTS		5
#define PADDLE_W		3
#define BALL_START_MS	170
#define BALL_HIT_MS		6
#define BALL_MIN_MS		75
#define CPU_START_MS	230
#define CPU_POINT_MS	25
#define CPU_MIN_MS		120
#define CPU_REACT_ROW	5	/* the CPU follows the ball once it is above this row */
#define PADDLE_FIRST_MS	150
#define PADDLE_RATE_MS	60

static int8 ball_x, ball_y, ball_dx, ball_dy;
static uint8 player_x, cpu_x;
static int8 cpu_aim;			/* offset from the ball the CPU aims for */
static uint8 player_pts, cpu_pts;
static uint16 ball_period;
static key_repeat_t key_left, key_right;

static void Show_Score(void)
{
	scores = (uint16)player_pts * 100 + cpu_pts;
}

static void Draw(uint8 show_ball)
{
	Screen_Clear();
	DispRAM[0] = (uint8)(0xE0 >> player_x);
	DispRAM[15] = (uint8)(0xE0 >> cpu_x);
	if(show_ball) DispRAM[ball_y] |= PIX(ball_x);
}

static void Player_Input(void)
{
	if(Key_Repeat(&key_left, !KEY_LEFT, PADDLE_FIRST_MS, PADDLE_RATE_MS) && player_x > 0)
		player_x--;
	if(Key_Repeat(&key_right, !KEY_RIGHT, PADDLE_FIRST_MS, PADDLE_RATE_MS) && player_x < 8-PADDLE_W)
		player_x++;
}

static void Cpu_Move(void)
{
	int8 target, centre;
	if(ball_dy > 0 && ball_y > CPU_REACT_ROW)
		target = ball_x + cpu_aim;
	else
		target = 3;
	centre = (int8)cpu_x + 1;
	if(target < centre && cpu_x > 0) cpu_x--;
	else if(target > centre && cpu_x < 8-PADDLE_W) cpu_x++;
}

/* Paddle zone hit by a ball arriving at nx from ball_x, or -1 for a miss. */
static int8 Paddle_Zone(uint8 paddle, int8 nx)
{
	if(nx >= (int8)paddle && nx < (int8)paddle + PADDLE_W) return nx - (int8)paddle;
	if(ball_x >= (int8)paddle && ball_x < (int8)paddle + PADDLE_W) return ball_x - (int8)paddle;
	return -1;
}

static void Bounce(int8 zone, int8 new_dy)
{
	ball_dy = new_dy;
	if(zone == 0) ball_dx = -1;
	else if(zone == PADDLE_W-1) ball_dx = 1;
	if(ball_period > BALL_MIN_MS + BALL_HIT_MS) ball_period -= BALL_HIT_MS;
}

/* Moves the ball one step: 0 = in play, 1 = player scored, 2 = CPU scored. */
static uint8 Ball_Step(void)
{
	int8 nx, ny, zone;

	nx = ball_x + ball_dx;
	if(nx < 0 || nx > 7)
	{
		ball_dx = -ball_dx;
		nx = ball_x + ball_dx;
		Sound_Tone(sound_ON, 3, 2);
	}
	ny = ball_y + ball_dy;

	if(ny == 0)
	{
		zone = Paddle_Zone(player_x, nx);
		if(zone < 0) { ball_x = nx; ball_y = 0; return 2; }
		Bounce(zone, 1);
		/* The CPU misjudges a little after each return. */
		cpu_aim = (int8)(rand() % 3) - 1;
		Sound_Tone(sound_ON, 5, 2);
		return 0;
	}
	if(ny == 15)
	{
		zone = Paddle_Zone(cpu_x, nx);
		if(zone < 0) { ball_x = nx; ball_y = 15; return 1; }
		Bounce(zone, -1);
		Sound_Tone(sound_ON, 8, 2);
		return 0;
	}
	ball_x = nx;
	ball_y = ny;
	return 0;
}

static uint16 Cpu_Period(void)
{
	uint16 faster = (uint16)player_pts * CPU_POINT_MS;
	return (faster + CPU_MIN_MS < CPU_START_MS) ? CPU_START_MS - faster : CPU_MIN_MS;
}

/* Plays one rally; returns 1 when the player scored, 2 when the CPU did. */
static uint8 Rally(void)
{
	uint16 ball_last, cpu_last, start;
	uint16 cpu_period = Cpu_Period();
	uint8 result;

	ball_x = 2 + (int8)(rand() % 4);
	ball_y = 8;
	ball_dx = (rand() & 1) ? 1 : -1;
	ball_dy = -1;
	ball_period = BALL_START_MS;
	cpu_aim = 0;

	/* Short pause with the ball blinking before the serve. */
	start = Clock_Now();
	while(!Clock_Elapsed(start, 800))
	{
		Player_Input();
		Draw((Clock_Now() & 0x80) == 0);
		Game_Show();
	}

	Sound_Tone(sound_ON, 12, 4);
	ball_last = Clock_Now();
	cpu_last = ball_last;
	while(1)
	{
		Player_Input();
		if(Clock_Elapsed(cpu_last, cpu_period))
		{
			cpu_last += cpu_period;
			Cpu_Move();
		}
		if(Clock_Elapsed(ball_last, ball_period))
		{
			ball_last = Clock_Now();
			result = Ball_Step();
			if(result) return result;
		}
		Draw(1);
		Game_Show();
	}
}

void Pong_Game(void)
{
	uint8 i, result;

	player_pts = 0;
	cpu_pts = 0;
	player_x = (8-PADDLE_W)/2;
	cpu_x = (8-PADDLE_W)/2;
	key_left.held = 0;
	key_right.held = 0;
	Show_Score();

	while(player_pts < WIN_POINTS && cpu_pts < WIN_POINTS)
	{
		result = Rally();
		if(result == 1) { player_pts++; Play_Music(sound_up); }
		else { cpu_pts++; Play_Music(sound_down); }
		Show_Score();
		for(i=0;i<3;i++)
		{
			Draw(1);
			Game_Wait(150);
			Draw(0);
			Game_Wait(150);
		}
	}

	if(player_pts == WIN_POINTS)
	{
		Play_Music(sound_game_start);
		Game_Wait(1200);
	}
	Sound_Stop();
}
