/* Interface between the hardware substitutes and the emulator host. */
#ifndef EMU_H
#define EMU_H

#include <stdint.h>

#define EMU_FOSC_HZ 24000000.0

/* Advance virtual time; runs the 1 ms Timer0 ISR, input, rendering and
 * wall-clock pacing as virtual time passes. */
void emu_advance_us(uint32_t us);

/* Display output state, integrated over time to obtain LED brightness. */
void emu_matrix_scan_begin(const uint8_t *buf, uint8_t duty);
void emu_matrix_point(uint8_t x, uint8_t y);
void emu_smg_begin(uint16_t value, uint8_t duty);
void emu_display_off(void);

/* File that holds the emulated data EEPROM. */
const char *emu_eeprom_path(void);

/* Firmware entry points called by the host. */
void firmware_main(void);
void T0_Timer_1ms_int(void);
void exint0(void);
void exint1(void);
void exint2(void);
void exint3(void);
void exint4(void);

#endif
