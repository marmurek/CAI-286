#include "config.h"

/* Breakout: 3-pixel paddle on the bottom row, bricks at the top.
 * The ball moves one cell per step diagonally. The outer cells of the paddle
 * send it left or right, the middle cell keeps its direction. A cleared wall
 * loads the next pattern with a faster ball. */

#define LIVES			3
#define PADDLE_W		3
#define LEVEL_COUNT		5
#define LEVEL_ROWS		5
#define BALL_START_MS	180
#define BALL_LEVEL_MS	15
#define BALL_MIN_MS		70
#define PADDLE_FIRST_MS	150
#define PADDLE_RATE_MS	60
#define SERVE_AUTO_MS	4000
#define LEVEL_BONUS		5

/* Brick rows from the top row (15) downwards. */
static __code uint8 level_bricks[LEVEL_COUNT][LEVEL_ROWS] =
{
	{0xFF,0xFF,0xFF,0x00,0x00},
	{0xFF,0xAA,0x55,0xFF,0x00},
	{0x18,0x3C,0x7E,0xFF,0x00},
	{0xE7,0xE7,0x00,0xFF,0xFF},
	{0xFF,0x81,0xBD,0xA5,0xFF},
};

static uint8 bricks[16];
static int8 ball_x, ball_y, ball_dx, ball_dy;
static uint8 paddle_x;
static uint8 level;
static uint16 ball_period;
static key_repeat_t key_left, key_right;

static void Level_Load(void)
{
	uint8 i;
	uint16 slower;
	for(i=0;i<16;i++) bricks[i] = 0;
	for(i=0;i<LEVEL_ROWS;i++) bricks[15-i] = level_bricks[level % LEVEL_COUNT][i];
	slower = (uint16)level * BALL_LEVEL_MS;
	ball_period = (slower + BALL_MIN_MS < BALL_START_MS) ? BALL_START_MS - slower : BALL_MIN_MS;
}

static uint8 Bricks_Left(void)
{
	uint8 i;
	for(i=0;i<16;i++) if(bricks[i]) return 1;
	return 0;
}

static void Draw(uint8 show_ball)
{
	uint8 i;
	for(i=0;i<16;i++) DispRAM[i] = bricks[i];
	DispRAM[0] |= (uint8)(0xE0 >> paddle_x);
	if(show_ball) DispRAM[ball_y] |= PIX(ball_x);
}

static void Paddle_Input(void)
{
	if(Key_Repeat(&key_left, !KEY_LEFT, PADDLE_FIRST_MS, PADDLE_RATE_MS) && paddle_x > 0)
		paddle_x--;
	if(Key_Repeat(&key_right, !KEY_RIGHT, PADDLE_FIRST_MS, PADDLE_RATE_MS) && paddle_x < 8-PADDLE_W)
		paddle_x++;
}

static void Brick_Hit(int8 x, int8 y)
{
	bricks[y] &= ~PIX(x);
	scores++;
	Sound_Tone(sound_ON, 8 + (uint8)(y & 3), 3);
}

/* Moves the ball one step; returns 0 when it drops past the paddle. */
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
	if(ny > 15)
	{
		ball_dy = -1;
		ny = ball_y - 1;
		Sound_Tone(sound_ON, 3, 2);
	}

	/* The cell straight ahead first, then the diagonal one. */
	if(bricks[ny] & PIX(ball_x))
	{
		Brick_Hit(ball_x, ny);
		ball_dy = -ball_dy;
		return 1;
	}
	if(bricks[ny] & PIX(nx))
	{
		Brick_Hit(nx, ny);
		ball_dy = -ball_dy;
		ball_dx = -ball_dx;
		return 1;
	}

	if(ny == 0)
	{
		zone = -1;
		if(nx >= (int8)paddle_x && nx < (int8)paddle_x + PADDLE_W)
			zone = nx - (int8)paddle_x;
		else if(ball_x >= (int8)paddle_x && ball_x < (int8)paddle_x + PADDLE_W)
			zone = ball_x - (int8)paddle_x;
		if(zone < 0)
		{
			ball_x = nx;
			ball_y = 0;
			return 0;
		}
		ball_dy = 1;
		if(zone == 0) ball_dx = -1;
		else if(zone == PADDLE_W-1) ball_dx = 1;
		Sound_Tone(sound_ON, 5, 2);
		return 1;
	}

	ball_x = nx;
	ball_y = ny;
	return 1;
}

/* Ball waits on the paddle until OK (or a timeout). */
static void Serve(void)
{
	uint16 start = Clock_Now();
	keypad = K_NULL;
	while(keypad != K_OK && !Clock_Elapsed(start, SERVE_AUTO_MS))
	{
		Paddle_Input();
		ball_x = paddle_x + 1;
		ball_y = 1;
		/* Blink the ball while waiting. */
		Draw((Clock_Now() & 0x100) == 0);
		Game_Show();
	}
	keypad = K_NULL;
	ball_dx = (rand() & 1) ? 1 : -1;
	ball_dy = 1;
	Sound_Tone(sound_ON, 12, 3);
}

/* Returns 1 when the wall was cleared, 0 when the ball was lost. */
static uint8 Play_Ball(void)
{
	uint16 last = Clock_Now();
	while(1)
	{
		Paddle_Input();
		if(Clock_Elapsed(last, ball_period))
		{
			last += ball_period;
			if(!Ball_Step()) return 0;
			if(!Bricks_Left()) return 1;
		}
		Draw(1);
		Game_Show();
	}
}

static void Show_Lives(uint8 lives)
{
	Screen_Digit(lives);
	Game_Wait(900);
}

void Breakout_Game(void)
{
	uint8 lives = LIVES;
	uint8 i;

	scores = 0;
	level = 0;
	paddle_x = (8-PADDLE_W)/2;
	key_left.held = 0;
	key_right.held = 0;
	Level_Load();
	Show_Lives(lives);

	while(lives)
	{
		Serve();
		if(Play_Ball())
		{
			scores += LEVEL_BONUS;
			Play_Music(sound_up);
			for(i=0;i<3;i++)
			{
				Screen_Clear();
				Game_Wait(150);
				Draw(1);
				Game_Wait(150);
			}
			level++;
			Level_Load();
		}
		else
		{
			lives--;
			Play_Music(sound_down);
			for(i=0;i<4;i++)
			{
				Draw(1);
				Game_Wait(150);
				Draw(0);
				Game_Wait(150);
			}
			if(lives) Show_Lives(lives);
		}
	}
	Sound_Stop();
}
