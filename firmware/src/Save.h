#ifndef SAVE_H
#define SAVE_H

#include "typedef.h"

/* Persistent settings (brightness, sound) and per-game records in the data
 * EEPROM. */

#define RECORD_SLOTS	24		/* games that can hold a record */
#define RECORD_NONE		0xFFFF

/* Loads the newest valid save into duty, sound_ON and the record table;
 * falls back to defaults when the EEPROM holds none. */
void Save_Load(void);
/* Writes a new save if brightness or sound differ from the stored ones. */
void Save_Settings(void);
uint16 Record_Get(uint8 game);
/* Stores the score if it beats the game's record; returns 1 for a new record. */
uint8 Record_Update(uint8 game, uint16 score);

#endif
