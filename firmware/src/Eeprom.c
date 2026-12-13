#include "config.h"

#define IAP_CMD_READ	1
#define IAP_CMD_PROGRAM	2
#define IAP_CMD_ERASE	3
/* IAPEN plus the wait-time setting for a system clock below 30 MHz. The RC
 * oscillator is trimmed to 24.03 MHz, just above the 24 MHz setting. */
#define IAP_ENABLE		0x80

static uint8 Iap_Command(uint8 cmd, uint16 addr, uint8 value)
{
	__bit ea = EA;
	EA = 0;
	IAP_CONTR = IAP_ENABLE;
	IAP_CMD = cmd;
	IAP_ADDRL = (uint8)addr;
	IAP_ADDRH = (uint8)(addr >> 8);
	IAP_DATA = value;
	/* The trigger sequence starts the operation; the CPU halts until it is done. */
	IAP_TRIG = 0x5A;
	IAP_TRIG = 0xA5;
	_nop_();
	value = IAP_DATA;
	/* Leave IAP disabled and pointing outside the EEPROM. */
	IAP_CONTR = 0;
	IAP_CMD = 0;
	IAP_TRIG = 0;
	IAP_ADDRH = 0x80;
	IAP_ADDRL = 0;
	EA = ea;
	return value;
}

uint8 Eeprom_Read(uint16 addr)
{
	return Iap_Command(IAP_CMD_READ, addr, 0);
}

void Eeprom_Program(uint16 addr, uint8 value)
{
	Iap_Command(IAP_CMD_PROGRAM, addr, value);
}

void Eeprom_Erase_Sector(uint16 addr)
{
	Iap_Command(IAP_CMD_ERASE, addr, 0);
}
