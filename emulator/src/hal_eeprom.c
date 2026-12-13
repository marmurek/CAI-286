/* PC substitute for firmware/src/Eeprom.c: the 1 KB data EEPROM is kept in a
 * file so settings and records survive restarts of the emulator. */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "emu.h"

static uint8 eeprom[EEPROM_SIZE];
static int loaded;

static void Eeprom_Load(void)
{
	FILE *f;
	if(loaded) return;
	loaded = 1;
	memset(eeprom, 0xFF, sizeof eeprom);
	f = fopen(emu_eeprom_path(), "rb");
	if(f)
	{
		if(fread(eeprom, 1, sizeof eeprom, f) != sizeof eeprom)
			memset(eeprom, 0xFF, sizeof eeprom);
		fclose(f);
	}
}

static void Eeprom_Store(void)
{
	FILE *f = fopen(emu_eeprom_path(), "wb");
	if(!f) return;
	fwrite(eeprom, 1, sizeof eeprom, f);
	fclose(f);
}

uint8 Eeprom_Read(uint16 addr)
{
	Eeprom_Load();
	return addr < EEPROM_SIZE ? eeprom[addr] : 0xFF;
}

void Eeprom_Program(uint16 addr, uint8 value)
{
	Eeprom_Load();
	if(addr >= EEPROM_SIZE) return;
	/* Programming can only clear bits, as on the chip. */
	eeprom[addr] &= value;
	Eeprom_Store();
}

void Eeprom_Erase_Sector(uint16 addr)
{
	Eeprom_Load();
	if(addr >= EEPROM_SIZE) return;
	memset(eeprom + (addr & ~(EEPROM_SECTOR_SIZE - 1)), 0xFF, EEPROM_SECTOR_SIZE);
	Eeprom_Store();
}
