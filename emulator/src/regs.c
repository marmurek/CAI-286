/* Storage for the SFRs and pins the firmware references.
 * Names and reset values follow the STC15F2K60S2 datasheet. */
#include <stdint.h>

#define REG(name, reset) volatile unsigned char name = (reset)

REG(P0, 0xFF);
REG(P1, 0xFF);
REG(P2, 0xFF);
REG(P3, 0xFF);
REG(P4, 0xFF);
REG(P5, 0xFF);
REG(P0M0, 0); REG(P0M1, 0);
REG(P1M0, 0); REG(P1M1, 0);
REG(P2M0, 0); REG(P2M1, 0);
REG(P3M0, 0); REG(P3M1, 0);
REG(P4M0, 0); REG(P4M1, 0);
REG(P5M0, 0); REG(P5M1, 0);

REG(AUXR, 0);
REG(TMOD, 0);
REG(TL0, 0);
REG(TH0, 0);
REG(T2L, 0);
REG(T2H, 0);
REG(IE2, 0);
REG(INT_CLKO, 0);
REG(IAP_CONTR, 0);

REG(EA, 0);
REG(ET0, 0);
REG(TR0, 0);
REG(EX0, 0);
REG(EX1, 0);
REG(IT0, 0);
REG(IT1, 0);

/* Pins from firmware/src/config.h. Buttons are active low with pull-ups. */
REG(beep, 1);
REG(KEY_UP, 1);
REG(KEY_DOWN, 1);
REG(KEY_LEFT, 1);
REG(KEY_RIGHT, 1);
REG(KEY_OK, 1);
