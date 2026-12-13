/* PC substitute for firmware/src/Delay.c. */
#include "config.h"
#include "emu.h"

/* The firmware delay loops are tuned for 33 MHz but run at 24 MHz,
 * so every delay takes 33/24 of its nominal length. */
#define DELAY_SCALE_NUM 33
#define DELAY_SCALE_DEN 24

void delayus(unsigned int n)
{
	emu_advance_us((uint32_t)n * DELAY_SCALE_NUM / DELAY_SCALE_DEN);
}

void delayms(unsigned int n)
{
	emu_advance_us((uint32_t)n * 1000u * DELAY_SCALE_NUM / DELAY_SCALE_DEN);
}
