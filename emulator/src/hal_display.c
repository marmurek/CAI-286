/* PC substitute for firmware/src/Display_Drives.c.
 * Reports what the LED matrix and the 7-segment display show and consumes
 * the time the bit-banged hardware routines take. */
#include "config.h"
#include "emu.h"

/* MatxDisp() scans 128 pixels, each slot ~100 delay-loop iterations plus
 * overhead: about 3.5 ms per call at 24 MHz on the 1T core. */
#define MATRIX_SCAN_US 3500
/* SMG_Display() lights three digits with ~100 delay-loop iterations each. */
#define SMG_SCAN_US 150

void ROW_data(uint8 rdata)
{
	(void)rdata;
	emu_display_off();
}

void DisPoint(uint8 x, uint8 y)
{
	/* Stays lit until the next scan, as on the hardware. */
	emu_matrix_point(x, y);
}

void MatxDisp(uint8 *buf, uint8 duty)
{
	emu_matrix_scan_begin(buf, duty);
	emu_advance_us(MATRIX_SCAN_US);
	emu_display_off();
}

void SMG_Display(uint16 goal, uint8 duty)
{
	emu_smg_begin(goal, duty);
	emu_advance_us(SMG_SCAN_US);
	emu_display_off();
}
