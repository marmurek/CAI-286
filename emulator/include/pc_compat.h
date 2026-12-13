/* Force-included into every firmware translation unit of the PC build.
 * Maps SDCC 8051 extensions onto standard C so the game code compiles
 * unchanged with gcc. SFRs and pins become plain globals defined in regs.c. */
#ifndef PC_COMPAT_H
#define PC_COMPAT_H

#define __code
#define __data
#define __xdata
#define __idata
#define __pdata
#define __bit unsigned char
#define __at(addr)
#define __sfr extern volatile unsigned char
#define __sfr16 extern volatile unsigned short
#define __sbit extern volatile unsigned char
#define __interrupt(n)
#define __using(n)

/* The firmware seeds rand() from TL0, which is constant at that point in the
 * emulator. The emulator substitutes its own seed (time or --seed). */
#define srand(seed) emu_srand(seed)
void emu_srand(unsigned int seed);

#endif
