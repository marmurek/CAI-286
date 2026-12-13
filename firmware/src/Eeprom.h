#ifndef EEPROM_H
#define EEPROM_H

/* Data EEPROM of the STC15F2K60S2: 1 KB in two 512-byte sectors, IAP
 * addresses 0x000-0x3FF. Programming can only clear bits; erasing a sector
 * sets all its bytes to 0xFF. Writes are blocked by the chip below the low
 * voltage threshold (eeprom_lvd_inhibit). The PC emulator replaces this
 * module with a file-backed implementation. */

#include "typedef.h"

#define EEPROM_SIZE			1024
#define EEPROM_SECTOR_SIZE	512

uint8 Eeprom_Read(uint16 addr);
void Eeprom_Program(uint16 addr, uint8 value);
void Eeprom_Erase_Sector(uint16 addr);

#endif
