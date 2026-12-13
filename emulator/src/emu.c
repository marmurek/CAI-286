/* PC emulator host for the STC15-Gamebox firmware.
 *
 * The game code runs unchanged on the PC; only the display driver, the
 * delays and the interrupt sources are substituted. Time is virtual: the
 * firmware consumes it through MatxDisp(), SMG_Display() and the delay
 * functions, and the Timer0 ISR fires every virtual millisecond. In
 * interactive mode virtual time is paced to the wall clock; in headless
 * mode it runs as fast as possible for scripted tests and screenshots. */
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "emu.h"
#include "layout.h"

extern volatile unsigned char AUXR, T2L, T2H, IAP_CONTR;
extern volatile unsigned char KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_OK;

#define RENDER_PERIOD_US 16667u
#define MAX_SCRIPT 1024

/* Brightness reference: fraction of time a pixel is lit when the main loop
 * does nothing but scan the matrix at duty 100 (1 slot of 128). */
#define MATRIX_REF_FRACTION (1.0 / 128.0)
/* 7-segment digits get a small share of a game loop iteration. */
#define SMG_REF_FRACTION (0.03 / 3.0)

enum { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_OK, BTN_COUNT };

typedef struct {
	volatile unsigned char *pin;
	void (*isr)(void);
	double x, y;
	const char *name;
} button_t;

static button_t buttons[BTN_COUNT] = {
	[BTN_UP] = {&KEY_UP, exint0, BTN_UP_X, BTN_UP_Y, "UP"},
	[BTN_DOWN] = {&KEY_DOWN, exint2, BTN_DOWN_X, BTN_DOWN_Y, "DOWN"},
	[BTN_LEFT] = {&KEY_LEFT, exint4, BTN_LEFT_X, BTN_LEFT_Y, "LEFT"},
	[BTN_RIGHT] = {&KEY_RIGHT, exint1, BTN_RIGHT_X, BTN_RIGHT_Y, "RIGHT"},
	[BTN_OK] = {&KEY_OK, exint3, BTN_OK_X, BTN_OK_Y, "OK"},
};

typedef enum { OUT_OFF, OUT_SCAN, OUT_POINT, OUT_SMG } out_mode_t;

typedef struct {
	enum { EV_PRESS, EV_RELEASE, EV_SHOT, EV_QUIT } kind;
	uint64_t t_us;
	int button;
	char path[256];
	int done;
} script_event_t;

static struct {
	/* options */
	int headless;
	int muted;
	double scale;
	const char *board_path;
	char eeprom_path[1024];
	int have_seed;
	unsigned int seed;
	char **argv;

	/* virtual time */
	uint64_t vt_us;
	uint64_t next_tick_us;
	uint64_t next_render_us;
	uint64_t window_start_us;
	uint64_t wall_base_ms;
	uint64_t vt_base_us;

	/* display output */
	out_mode_t out;
	uint8_t scan_buf[16];
	uint8_t scan_duty;
	uint8_t point_x, point_y;
	uint16_t smg_value;
	uint8_t smg_duty;
	double px_acc[16][8]; /* lit microseconds per firmware row/column */
	double seg_acc[3][7];
	uint64_t acc_from_us;

	/* host */
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Texture *texture;
	SDL_Surface *canvas;
	SDL_Surface *board;
	double sx, sy;
	int mouse_button;
	SDL_AudioDeviceID audio;
	double audio_phase;
	int buzzer_active;

	script_event_t script[MAX_SCRIPT];
	int script_len;
} emu;

/* ------------------------------------------------------------------------ */
/* Drawing on the ARGB8888 canvas                                            */

typedef struct {
	double r, g, b;
} rgb_t;

static rgb_t rgb(double r, double g, double b)
{
	rgb_t c = {r, g, b};
	return c;
}

static rgb_t mix(rgb_t a, rgb_t b, double t)
{
	return rgb(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t);
}

static void blend_px(int x, int y, rgb_t c, double alpha)
{
	if (x < 0 || y < 0 || x >= emu.canvas->w || y >= emu.canvas->h || alpha <= 0.0)
		return;
	if (alpha > 1.0)
		alpha = 1.0;
	Uint32 *p = (Uint32 *)((Uint8 *)emu.canvas->pixels + y * emu.canvas->pitch) + x;
	double r = (*p >> 16) & 0xFF, g = (*p >> 8) & 0xFF, b = *p & 0xFF;
	r += (c.r - r) * alpha;
	g += (c.g - g) * alpha;
	b += (c.b - b) * alpha;
	*p = 0xFF000000u | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
}

/* Rectangle in reference coordinates with optional rounded corners. */
static void fill_rect(double x, double y, double w, double h, double radius, rgb_t c, double alpha)
{
	int x0 = (int)floor(x * emu.sx), y0 = (int)floor(y * emu.sy);
	int x1 = (int)ceil((x + w) * emu.sx), y1 = (int)ceil((y + h) * emu.sy);
	double rr = radius * emu.sx;
	for (int py = y0; py < y1; py++) {
		for (int px = x0; px < x1; px++) {
			double a = alpha;
			if (rr > 0.0) {
				double cx = px + 0.5, cy = py + 0.5;
				double dx = 0.0, dy = 0.0;
				if (cx < x0 + rr)
					dx = x0 + rr - cx;
				else if (cx > x1 - rr)
					dx = cx - (x1 - rr);
				if (cy < y0 + rr)
					dy = y0 + rr - cy;
				else if (cy > y1 - rr)
					dy = cy - (y1 - rr);
				double d = sqrt(dx * dx + dy * dy) - rr;
				if (d > 0.5)
					continue;
				if (d > -0.5)
					a *= 0.5 - d;
			}
			blend_px(px, py, c, a);
		}
	}
}

static void fill_circle(double cx, double cy, double r, rgb_t c, double alpha)
{
	double pcx = cx * emu.sx, pcy = cy * emu.sy, pr = r * emu.sx;
	for (int py = (int)(pcy - pr - 1); py <= (int)(pcy + pr + 1); py++) {
		for (int px = (int)(pcx - pr - 1); px <= (int)(pcx + pr + 1); px++) {
			double d = hypot(px + 0.5 - pcx, py + 0.5 - pcy) - pr;
			if (d > 0.5)
				continue;
			blend_px(px, py, c, d > -0.5 ? alpha * (0.5 - d) : alpha);
		}
	}
}

static void ring(double cx, double cy, double r, double width, rgb_t c, double alpha)
{
	double pcx = cx * emu.sx, pcy = cy * emu.sy, pr = r * emu.sx, pw = width * emu.sx / 2.0;
	for (int py = (int)(pcy - pr - pw - 1); py <= (int)(pcy + pr + pw + 1); py++) {
		for (int px = (int)(pcx - pr - pw - 1); px <= (int)(pcx + pr + pw + 1); px++) {
			double d = fabs(hypot(px + 0.5 - pcx, py + 0.5 - pcy) - pr) - pw;
			if (d > 0.5)
				continue;
			blend_px(px, py, c, d > -0.5 ? alpha * (0.5 - d) : alpha);
		}
	}
}

/* Board drawn from primitives when no photo is available. */
static void draw_procedural_board(void)
{
	SDL_FillRect(emu.canvas, NULL, SDL_MapRGB(emu.canvas->format, 0x2a, 0x2c, 0x30));
	fill_rect(8, 8, REF_W - 16, REF_H - 16, 34, rgb(170, 205, 235), 1.0);
	fill_rect(22, 22, REF_W - 44, REF_H - 44, 26, rgb(30, 92, 170), 1.0);
	fill_rect(88, 28, 316, 630, 4, rgb(18, 18, 20), 1.0);
	fill_rect(SMG_BOX_X - 6, SMG_BOX_Y - 6, SMG_BOX_W + 12, SMG_BOX_H + 12, 4, rgb(15, 15, 15), 1.0);
	fill_rect(447, 185, 165, 485, 6, rgb(40, 40, 44), 1.0);
	for (int i = 0; i < 20; i++) {
		fill_rect(437, 196 + i * 23.6, 12, 8, 1, rgb(190, 190, 190), 1.0);
		fill_rect(610, 196 + i * 23.6, 12, 8, 1, rgb(190, 190, 190), 1.0);
	}
	for (int b = 0; b < BTN_COUNT; b++) {
		fill_rect(buttons[b].x - 62, buttons[b].y - 62, 124, 124, 10, rgb(25, 25, 28), 1.0);
		fill_circle(buttons[b].x, buttons[b].y, BTN_R, rgb(225, 70, 50), 1.0);
		ring(buttons[b].x, buttons[b].y, BTN_R - 3, 5, rgb(160, 40, 30), 0.8);
	}
	fill_circle(BUZZER_X, BUZZER_Y, BUZZER_R, rgb(20, 20, 20), 1.0);
	fill_circle(BUZZER_X, BUZZER_Y, 8, rgb(60, 60, 60), 1.0);
	fill_rect(545, 950, 80, 28, 3, rgb(190, 190, 195), 1.0);
	fill_rect(195, 950, 60, 30, 3, rgb(190, 190, 195), 1.0);
}

static double matrix_cell_x(int screen_col)
{
	return MTX_X0 + screen_col * MTX_DX;
}

static double matrix_cell_y(int screen_row)
{
	return screen_row < 8 ? MTX_Y0_TOP + screen_row * MTX_DY : MTX_Y0_BOT + (screen_row - 8) * MTX_DY;
}

/* Segment rectangles a..g relative to the digit center. */
static void segment_rect(int seg, double *x, double *y, double *w, double *h)
{
	const double W = SMG_DIGIT_W, H = SMG_DIGIT_H, T = SMG_SEG_T;
	switch (seg) {
	case 0: *x = -W / 2 + T / 2; *y = -H / 2; *w = W - T; *h = T; break;
	case 1: *x = W / 2 - T; *y = -H / 2 + T / 2; *w = T; *h = H / 2 - T / 2; break;
	case 2: *x = W / 2 - T; *y = 0; *w = T; *h = H / 2 - T / 2; break;
	case 3: *x = -W / 2 + T / 2; *y = H / 2 - T; *w = W - T; *h = T; break;
	case 4: *x = -W / 2; *y = 0; *w = T; *h = H / 2 - T / 2; break;
	case 5: *x = -W / 2; *y = -H / 2 + T / 2; *w = T; *h = H / 2 - T / 2; break;
	default: *x = -W / 2 + T / 2; *y = -T / 2; *w = W - T; *h = T; break;
	}
}

/* Perceived brightness from the lit-time fraction relative to a reference. */
static double brightness(double lit_us, double window_us, double ref_fraction)
{
	if (window_us <= 0.0 || lit_us <= 0.0)
		return 0.0;
	double b = lit_us / (window_us * ref_fraction);
	if (b > 1.0)
		b = 1.0;
	return sqrt(b);
}

static void reset_accumulators(void)
{
	memset(emu.px_acc, 0, sizeof emu.px_acc);
	memset(emu.seg_acc, 0, sizeof emu.seg_acc);
	emu.acc_from_us = emu.vt_us;
}

static void render(void)
{
	double window_us = (double)(emu.vt_us - emu.acc_from_us);

	SDL_BlitSurface(emu.board, NULL, emu.canvas, NULL);

	/* Firmware row 0 is the bottom row, bit 7 the leftmost column. */
	/* Red 1388B modules as fitted to the CAI-268 kit. */
	const rgb_t led_off = rgb(196, 198, 192), led_on = rgb(255, 36, 24);
	for (int row = 0; row < 16; row++) {
		for (int bit = 0; bit < 8; bit++) {
			int sr = 15 - row, sc = 7 - bit;
			double b = brightness(emu.px_acc[row][bit], window_us, MATRIX_REF_FRACTION);
			double cx = matrix_cell_x(sc), cy = matrix_cell_y(sr);
			fill_rect(cx - MTX_CELL / 2, cy - MTX_CELL / 2, MTX_CELL, MTX_CELL, 2, mix(led_off, led_on, b), 1.0);
			if (b > 0.0)
				fill_rect(cx - MTX_CELL / 2 - 3, cy - MTX_CELL / 2 - 3, MTX_CELL + 6, MTX_CELL + 6, 6, led_on, 0.25 * b);
		}
	}

	fill_rect(SMG_BOX_X, SMG_BOX_Y, SMG_BOX_W, SMG_BOX_H, 3, rgb(14, 10, 10), 1.0);
	const rgb_t seg_off = rgb(48, 16, 16), seg_on = rgb(255, 40, 30);
	for (int d = 0; d < 3; d++) {
		double cx = SMG_DIGIT_X0 + d * SMG_DIGIT_DX, cy = SMG_DIGIT_Y;
		for (int s = 0; s < 7; s++) {
			double x, y, w, h;
			double b = brightness(emu.seg_acc[d][s], window_us, SMG_REF_FRACTION);
			segment_rect(s, &x, &y, &w, &h);
			fill_rect(cx + x + 1, cy + y + 1, w - 2, h - 2, 2, mix(seg_off, seg_on, b), 1.0);
		}
		fill_circle(cx + SMG_DIGIT_W / 2 + 7, cy + SMG_DIGIT_H / 2 - 4, 4, seg_off, 1.0);
	}

	for (int b = 0; b < BTN_COUNT; b++) {
		if (*buttons[b].pin == 0) {
			fill_circle(buttons[b].x, buttons[b].y, BTN_R, rgb(0, 0, 0), 0.35);
			ring(buttons[b].x, buttons[b].y, BTN_R + 4, 4, rgb(255, 255, 255), 0.7);
		}
	}
	if (emu.buzzer_active) {
		ring(BUZZER_X, BUZZER_Y, BUZZER_R + 8, 3, rgb(255, 230, 120), 0.8);
		ring(BUZZER_X, BUZZER_Y, BUZZER_R + 18, 3, rgb(255, 230, 120), 0.45);
	}

	reset_accumulators();
}

static void present(void)
{
	if (emu.headless)
		return;
	SDL_UpdateTexture(emu.texture, NULL, emu.canvas->pixels, emu.canvas->pitch);
	SDL_RenderClear(emu.renderer);
	SDL_RenderCopy(emu.renderer, emu.texture, NULL, NULL);
	SDL_RenderPresent(emu.renderer);
}

/* ------------------------------------------------------------------------ */
/* Display state integration                                                 */

static const uint8_t smg_digit_segments[10] = {
	/* bit n = segment a..g, as in SMG_Num() */
	0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,
};

static void accumulate(uint32_t us)
{
	switch (emu.out) {
	case OUT_SCAN:
		for (int row = 0; row < 16; row++)
			for (int bit = 0; bit < 8; bit++)
				if (emu.scan_buf[row] & (1u << bit))
					emu.px_acc[row][bit] += us / 128.0 * emu.scan_duty / 100.0;
		break;
	case OUT_POINT:
		/* DisPoint(x, y) drives column LED_Dx, i.e. data bit x. */
		if (emu.point_x < 8 && emu.point_y < 16)
			emu.px_acc[emu.point_y][emu.point_x] += us;
		break;
	case OUT_SMG: {
		/* SMG_Num() has no pattern for values above 9: the digit stays dark. */
		unsigned digits[3] = {emu.smg_value / 100u, emu.smg_value / 10u % 10u, emu.smg_value % 10u};
		for (int d = 0; d < 3; d++) {
			if (digits[d] > 9)
				continue;
			for (int s = 0; s < 7; s++)
				if (smg_digit_segments[digits[d]] & (1u << s))
					emu.seg_acc[d][s] += us / 3.0 * emu.smg_duty / 100.0;
		}
		break;
	}
	case OUT_OFF:
		break;
	}
}

void emu_matrix_scan_begin(const uint8_t *buf, uint8_t duty)
{
	memcpy(emu.scan_buf, buf, sizeof emu.scan_buf);
	emu.scan_duty = duty > 100 ? 100 : duty;
	emu.out = OUT_SCAN;
}

void emu_matrix_point(uint8_t x, uint8_t y)
{
	emu.point_x = x;
	emu.point_y = y;
	emu.out = OUT_POINT;
}

void emu_smg_begin(uint16_t value, uint8_t duty)
{
	emu.smg_value = value;
	emu.smg_duty = duty > 100 ? 100 : duty;
	emu.out = OUT_SMG;
}

void emu_display_off(void)
{
	emu.out = OUT_OFF;
}

void emu_srand(unsigned int seed)
{
	(void)seed;
	srand(emu.have_seed ? emu.seed : (unsigned int)SDL_GetPerformanceCounter());
}

/* ------------------------------------------------------------------------ */
/* Input, audio, script                                                      */

static void button_set(int b, int pressed)
{
	if (pressed && *buttons[b].pin) {
		*buttons[b].pin = 0;
		buttons[b].isr(); /* falling edge on INTx */
	} else if (!pressed) {
		*buttons[b].pin = 1;
	}
}

static int button_from_key(SDL_Keycode k)
{
	switch (k) {
	case SDLK_UP: case SDLK_w: return BTN_UP;
	case SDLK_DOWN: case SDLK_s: return BTN_DOWN;
	case SDLK_LEFT: case SDLK_a: return BTN_LEFT;
	case SDLK_RIGHT: case SDLK_d: return BTN_RIGHT;
	case SDLK_RETURN: case SDLK_SPACE: case SDLK_KP_ENTER: return BTN_OK;
	default: return -1;
	}
}

static int button_at(int wx, int wy)
{
	int ww, wh;
	SDL_GetWindowSize(emu.window, &ww, &wh);
	double rx = wx * (double)REF_W / ww, ry = wy * (double)REF_H / wh;
	for (int b = 0; b < BTN_COUNT; b++)
		if (hypot(rx - buttons[b].x, ry - buttons[b].y) <= BTN_R + 6)
			return b;
	return -1;
}

static int button_from_name(const char *s)
{
	for (int b = 0; b < BTN_COUNT; b++)
		if (strcasecmp(s, buttons[b].name) == 0)
			return b;
	return -1;
}

static void handle_events(void)
{
	SDL_Event e;
	while (SDL_PollEvent(&e)) {
		switch (e.type) {
		case SDL_QUIT:
			exit(0);
		case SDL_KEYDOWN:
			if (e.key.keysym.sym == SDLK_ESCAPE)
				exit(0);
			if (e.key.keysym.sym == SDLK_m)
				emu.muted = !emu.muted;
			if (!e.key.repeat) {
				int b = button_from_key(e.key.keysym.sym);
				if (b >= 0)
					button_set(b, 1);
			}
			break;
		case SDL_KEYUP: {
			int b = button_from_key(e.key.keysym.sym);
			if (b >= 0)
				button_set(b, 0);
			break;
		}
		case SDL_MOUSEBUTTONDOWN:
			if (e.button.button == SDL_BUTTON_LEFT) {
				emu.mouse_button = button_at(e.button.x, e.button.y);
				if (emu.mouse_button >= 0)
					button_set(emu.mouse_button, 1);
			}
			break;
		case SDL_MOUSEBUTTONUP:
			if (e.button.button == SDL_BUTTON_LEFT && emu.mouse_button >= 0) {
				button_set(emu.mouse_button, 0);
				emu.mouse_button = -1;
			}
			break;
		}
	}
}

/* Timer2 output frequency in Hz while TR2 runs; 0 when silent. The ISR
 * toggles the buzzer pin on every overflow, giving half the overflow rate. */
static double buzzer_frequency(void)
{
	if (!(AUXR & 0x10))
		return 0.0;
	unsigned reload = ((unsigned)T2H << 8) | T2L;
	double clk = (AUXR & 0x04) ? EMU_FOSC_HZ : EMU_FOSC_HZ / 12.0;
	double f = clk / (65536.0 - reload) / 2.0;
	/* Rest notes use a reload far above the audible range. */
	return (f < 20.0 || f > 12000.0) ? 0.0 : f;
}

static void audio_callback(void *userdata, Uint8 *stream, int len)
{
	(void)userdata;
	int16_t *out = (int16_t *)stream;
	int n = len / (int)sizeof(int16_t);
	double f = emu.muted ? 0.0 : buzzer_frequency();
	for (int i = 0; i < n; i++) {
		if (f == 0.0) {
			out[i] = 0;
			continue;
		}
		emu.audio_phase += f / 44100.0;
		emu.audio_phase -= floor(emu.audio_phase);
		out[i] = emu.audio_phase < 0.5 ? 2500 : -2500;
	}
}

static int shot_due(void)
{
	for (int i = 0; i < emu.script_len; i++)
		if (!emu.script[i].done && emu.script[i].kind == EV_SHOT && emu.script[i].t_us <= emu.vt_us)
			return 1;
	return 0;
}

static void run_script(void)
{
	for (int i = 0; i < emu.script_len; i++) {
		script_event_t *ev = &emu.script[i];
		if (ev->done || ev->t_us > emu.vt_us)
			continue;
		ev->done = 1;
		switch (ev->kind) {
		case EV_PRESS: button_set(ev->button, 1); break;
		case EV_RELEASE: button_set(ev->button, 0); break;
		case EV_SHOT:
			if (SDL_SaveBMP(emu.canvas, ev->path) != 0)
				fprintf(stderr, "emu: cannot save %s: %s\n", ev->path, SDL_GetError());
			else
				printf("emu: saved %s at %.3f s\n", ev->path, emu.vt_us / 1e6);
			break;
		case EV_QUIT: exit(0);
		}
	}
}

/* ------------------------------------------------------------------------ */
/* Virtual time                                                              */

static void request_isp_reset(void)
{
	/* UP+DOWN makes the firmware write IAP_CONTR = 0x60 (reset into the ISP
	 * bootloader). The emulator restarts the program instead. */
	IAP_CONTR = 0;
	printf("emu: ISP reset requested (UP+DOWN), restarting\n");
	fflush(stdout);
	SDL_Quit();
	execv("/proc/self/exe", emu.argv);
	exit(0);
}

static void frame(void)
{
	if (!emu.headless)
		handle_events();
	emu.buzzer_active = buzzer_frequency() > 0.0 && !emu.muted;
	/* Headless runs only compose the view when a screenshot needs it. */
	if (!emu.headless || shot_due())
		render();
	else
		reset_accumulators();
	run_script();
	present();

	if (!emu.headless) {
		uint64_t wall_ms = SDL_GetTicks64() - emu.wall_base_ms;
		uint64_t virt_ms = (emu.vt_us - emu.vt_base_us) / 1000u;
		if (virt_ms > wall_ms)
			SDL_Delay((Uint32)(virt_ms - wall_ms));
		else if (wall_ms - virt_ms > 250) {
			/* Host stalled; resynchronise instead of fast-forwarding. */
			emu.wall_base_ms = SDL_GetTicks64();
			emu.vt_base_us = emu.vt_us;
		}
	}
}

void emu_advance_us(uint32_t us)
{
	while (us > 0) {
		uint64_t next = emu.next_tick_us < emu.next_render_us ? emu.next_tick_us : emu.next_render_us;
		uint32_t step = (next > emu.vt_us && next - emu.vt_us < us) ? (uint32_t)(next - emu.vt_us) : us;
		accumulate(step);
		emu.vt_us += step;
		us -= step;

		while (emu.vt_us >= emu.next_tick_us) {
			emu.next_tick_us += 1000u;
			T0_Timer_1ms_int();
			if (IAP_CONTR == 0x60)
				request_isp_reset();
		}
		if (emu.vt_us >= emu.next_render_us) {
			emu.next_render_us += RENDER_PERIOD_US;
			frame();
		}
	}
}

/* ------------------------------------------------------------------------ */
/* Setup                                                                     */

static void usage(const char *prog)
{
	printf("Usage: %s [options]\n"
	       "  --board FILE        board image (BMP); default: board.bmp next to the program\n"
	       "  --no-board          draw the board from primitives\n"
	       "  --eeprom FILE       emulated EEPROM file (default: eeprom.bin next to the program)\n"
	       "  --scale F           window scale (default: fit 90%% of the screen height)\n"
	       "  --mute              start without sound (toggle with M)\n"
	       "  --seed N            fixed random seed\n"
	       "  --headless          no window, no pacing; for scripted runs\n"
	       "  --press T:KEY[:MS]  press KEY (UP DOWN LEFT RIGHT OK) at T ms for MS ms (default 80)\n"
	       "  --shot T:FILE       save the view as BMP at T ms\n"
	       "  --quit T            exit at T ms\n"
	       "Keys: arrows/WASD, Enter/Space = OK, M = mute, Esc = quit. UP+DOWN = ISP reset.\n",
	       prog);
}

static script_event_t *script_add(void)
{
	if (emu.script_len >= MAX_SCRIPT) {
		fprintf(stderr, "emu: too many script events\n");
		exit(2);
	}
	script_event_t *ev = &emu.script[emu.script_len++];
	memset(ev, 0, sizeof *ev);
	return ev;
}

static void parse_args(int argc, char **argv)
{
	for (int i = 1; i < argc; i++) {
		const char *a = argv[i];
		const char *v = i + 1 < argc ? argv[i + 1] : NULL;
		if (!strcmp(a, "--headless")) {
			emu.headless = 1;
		} else if (!strcmp(a, "--mute")) {
			emu.muted = 1;
		} else if (!strcmp(a, "--no-board")) {
			emu.board_path = "";
		} else if (!strcmp(a, "--board") && v) {
			emu.board_path = v;
			i++;
		} else if (!strcmp(a, "--eeprom") && v) {
			snprintf(emu.eeprom_path, sizeof emu.eeprom_path, "%s", v);
			i++;
		} else if (!strcmp(a, "--scale") && v) {
			emu.scale = atof(v);
			i++;
		} else if (!strcmp(a, "--seed") && v) {
			emu.have_seed = 1;
			emu.seed = (unsigned)strtoul(v, NULL, 0);
			i++;
		} else if (!strcmp(a, "--press") && v) {
			char key[16] = {0};
			unsigned long t = 0, dur = 80;
			if (sscanf(v, "%lu:%15[A-Za-z]:%lu", &t, key, &dur) < 2 || button_from_name(key) < 0) {
				fprintf(stderr, "emu: bad --press %s\n", v);
				exit(2);
			}
			script_event_t *p = script_add();
			p->kind = EV_PRESS;
			p->t_us = t * 1000u;
			p->button = button_from_name(key);
			script_event_t *r = script_add();
			r->kind = EV_RELEASE;
			r->t_us = (t + dur) * 1000u;
			r->button = p->button;
			i++;
		} else if (!strcmp(a, "--shot") && v) {
			unsigned long t = 0;
			char path[256] = {0};
			if (sscanf(v, "%lu:%255s", &t, path) != 2) {
				fprintf(stderr, "emu: bad --shot %s\n", v);
				exit(2);
			}
			script_event_t *s = script_add();
			s->kind = EV_SHOT;
			s->t_us = t * 1000u;
			snprintf(s->path, sizeof s->path, "%s", path);
			i++;
		} else if (!strcmp(a, "--quit") && v) {
			script_event_t *q = script_add();
			q->kind = EV_QUIT;
			q->t_us = strtoull(v, NULL, 0) * 1000u;
			i++;
		} else {
			usage(argv[0]);
			exit(!strcmp(a, "--help") || !strcmp(a, "-h") ? 0 : 2);
		}
	}
}

/* Directory of the running program, with a trailing slash. */
static void exe_dir(char *out, size_t size)
{
	ssize_t n = readlink("/proc/self/exe", out, size - 1);
	if (n <= 0) {
		out[0] = '\0';
		return;
	}
	out[n] = '\0';
	char *slash = strrchr(out, '/');
	if (slash)
		slash[1] = '\0';
	else
		out[0] = '\0';
}

const char *emu_eeprom_path(void)
{
	if (!emu.eeprom_path[0]) {
		char dir[900];
		exe_dir(dir, sizeof dir);
		snprintf(emu.eeprom_path, sizeof emu.eeprom_path, "%seeprom.bin", dir);
	}
	return emu.eeprom_path;
}

static void load_board(const char *argv0)
{
	char path[1024];
	if (emu.board_path && !*emu.board_path)
		return;
	if (emu.board_path) {
		snprintf(path, sizeof path, "%s", emu.board_path);
	} else {
		char exe[1024];
		ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
		if (n <= 0)
			snprintf(exe, sizeof exe, "%s", argv0);
		else
			exe[n] = '\0';
		char *slash = strrchr(exe, '/');
		if (slash)
			slash[1] = '\0';
		else
			exe[0] = '\0';
		snprintf(path, sizeof path, "%sboard.bmp", exe);
	}
	SDL_Surface *img = SDL_LoadBMP(path);
	if (!img) {
		if (emu.board_path)
			fprintf(stderr, "emu: cannot load %s: %s\n", path, SDL_GetError());
		return;
	}
	emu.board = SDL_ConvertSurfaceFormat(img, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_FreeSurface(img);
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IOLBF, 0);
	emu.argv = argv;
	emu.mouse_button = -1;
	parse_args(argc, argv);

	Uint32 flags = emu.headless ? 0 : SDL_INIT_VIDEO | (emu.muted ? 0 : SDL_INIT_AUDIO);
	if (SDL_Init(flags) != 0) {
		fprintf(stderr, "emu: SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	atexit(SDL_Quit);

	load_board(argv[0]);
	int cw = emu.board ? emu.board->w : REF_W, ch = emu.board ? emu.board->h : REF_H;
	emu.canvas = SDL_CreateRGBSurfaceWithFormat(0, cw, ch, 32, SDL_PIXELFORMAT_ARGB8888);
	emu.sx = (double)cw / REF_W;
	emu.sy = (double)ch / REF_H;
	if (!emu.board) {
		draw_procedural_board();
		emu.board = SDL_ConvertSurfaceFormat(emu.canvas, SDL_PIXELFORMAT_ARGB8888, 0);
	}

	if (!emu.headless) {
		if (emu.scale <= 0.0) {
			SDL_Rect usable;
			emu.scale = 1.0;
			if (SDL_GetDisplayUsableBounds(0, &usable) == 0 && usable.h > 0)
				emu.scale = usable.h * 0.9 / ch;
		}
		SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
		emu.window = SDL_CreateWindow("STC-Konsolka emulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		                              (int)(cw * emu.scale), (int)(ch * emu.scale), SDL_WINDOW_RESIZABLE);
		emu.renderer = SDL_CreateRenderer(emu.window, -1, 0);
		if (!emu.window || !emu.renderer) {
			fprintf(stderr, "emu: cannot create window: %s\n", SDL_GetError());
			return 1;
		}
		SDL_RenderSetLogicalSize(emu.renderer, cw, ch);
		emu.texture = SDL_CreateTexture(emu.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, cw, ch);

		if (!emu.muted) {
			SDL_AudioSpec want = {0}, have;
			want.freq = 44100;
			want.format = AUDIO_S16SYS;
			want.channels = 1;
			want.samples = 512;
			want.callback = audio_callback;
			emu.audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
			if (emu.audio)
				SDL_PauseAudioDevice(emu.audio, 0);
			else
				fprintf(stderr, "emu: no audio: %s\n", SDL_GetError());
		}
	}

	emu.next_tick_us = 1000u;
	emu.next_render_us = RENDER_PERIOD_US;
	emu.wall_base_ms = SDL_GetTicks64();
	firmware_main();
	return 0;
}
