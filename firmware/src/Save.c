#include "config.h"

/* Save records are appended to fixed 64-byte slots across both EEPROM sectors
 * (16 slots). Each save goes to the slot after the newest one; entering a
 * sector erases it first, so the other sector always keeps the previous save
 * and a power loss during an erase or write loses at most the newest change.
 * The magic byte is programmed last: a slot with a partial record stays
 * invalid. This spreads the wear over 8 saves per sector erase. */

#define SAVE_MAGIC		0x5A
#define SLOT_SIZE		64
#define SLOT_COUNT		(EEPROM_SIZE / SLOT_SIZE)
#define SLOTS_PER_SECTOR	(EEPROM_SECTOR_SIZE / SLOT_SIZE)
#define DEFAULT_DUTY	80

/* Offsets inside a slot. */
#define OFS_MAGIC		0
#define OFS_SEQ			1		/* 16-bit, little-endian */
#define OFS_DUTY		3
#define OFS_SOUND		4
#define OFS_RECORDS		5		/* RECORD_SLOTS x 16-bit, little-endian */
#define OFS_CHECK		(OFS_RECORDS + 2*RECORD_SLOTS)
#define RECORD_LEN		(OFS_CHECK + 1)

/* Games where a lower score is better, and games whose score is
 * player*100 + cpu (match against the CPU). */
#define GAME_REACTION	11
#define GAME_PONG		8
#define GAME_TRON		10

static uint8 save_buf[RECORD_LEN];
static uint16 records[RECORD_SLOTS];
static uint16 save_seq;
static uint8 save_slot;			/* slot of the newest save */
static uint8 saved_duty, saved_sound;

static uint8 Checksum(void)
{
	uint8 i, sum = 0;
	for(i=0;i<OFS_CHECK;i++) sum += save_buf[i];
	return (uint8)~sum;
}

static uint8 Slot_Read(uint8 slot)
{
	uint8 i;
	uint16 base = (uint16)slot * SLOT_SIZE;
	for(i=0;i<RECORD_LEN;i++) save_buf[i] = Eeprom_Read(base + i);
	return save_buf[OFS_MAGIC] == SAVE_MAGIC && save_buf[OFS_CHECK] == Checksum();
}

static uint16 Buf_Word(uint8 ofs)
{
	return save_buf[ofs] | ((uint16)save_buf[ofs+1] << 8);
}

void Save_Load(void)
{
	uint8 slot, i, found = 0;
	uint16 seq;

	for(slot=0; slot<SLOT_COUNT; slot++)
	{
		if(!Slot_Read(slot)) continue;
		seq = Buf_Word(OFS_SEQ);
		/* Newest by wrap-around sequence number. */
		if(!found || (int16)(seq - save_seq) > 0)
		{
			found = 1;
			save_seq = seq;
			save_slot = slot;
		}
	}

	if(found)
	{
		Slot_Read(save_slot);
		duty = save_buf[OFS_DUTY];
		sound_ON = save_buf[OFS_SOUND] != 0;
		for(i=0;i<RECORD_SLOTS;i++) records[i] = Buf_Word(OFS_RECORDS + 2*i);
	}
	else
	{
		/* The first save goes to slot 0, which erases sector 0. */
		save_seq = 0;
		save_slot = SLOT_COUNT - 1;
		duty = DEFAULT_DUTY;
		sound_ON = 1;
		for(i=0;i<RECORD_SLOTS;i++) records[i] = RECORD_NONE;
	}
	if(duty < 10 || duty > 100) duty = DEFAULT_DUTY;
	saved_duty = duty;
	saved_sound = sound_ON;
}

static void Save_Write(void)
{
	uint8 i, slot;
	uint16 base;

	save_seq++;
	slot = (uint8)((save_slot + 1) % SLOT_COUNT);
	if(slot % SLOTS_PER_SECTOR == 0)
		Eeprom_Erase_Sector((uint16)slot * SLOT_SIZE);

	save_buf[OFS_MAGIC] = SAVE_MAGIC;
	save_buf[OFS_SEQ] = (uint8)save_seq;
	save_buf[OFS_SEQ+1] = (uint8)(save_seq >> 8);
	save_buf[OFS_DUTY] = duty;
	save_buf[OFS_SOUND] = sound_ON;
	for(i=0;i<RECORD_SLOTS;i++)
	{
		save_buf[OFS_RECORDS + 2*i] = (uint8)records[i];
		save_buf[OFS_RECORDS + 2*i + 1] = (uint8)(records[i] >> 8);
	}
	save_buf[OFS_CHECK] = Checksum();

	base = (uint16)slot * SLOT_SIZE;
	for(i=1;i<RECORD_LEN;i++) Eeprom_Program(base + i, save_buf[i]);
	Eeprom_Program(base + OFS_MAGIC, SAVE_MAGIC);

	save_slot = slot;
	saved_duty = duty;
	saved_sound = sound_ON;
}

void Save_Settings(void)
{
	if(duty != saved_duty || (uint8)sound_ON != saved_sound) Save_Write();
}

uint16 Record_Get(uint8 game)
{
	if(game < 1 || game > RECORD_SLOTS) return RECORD_NONE;
	return records[game-1];
}

/* Comparison key, larger is better. Matches against the CPU rank by own
 * points first, then by fewer points conceded. */
static uint16 Record_Key(uint8 game, uint16 score)
{
	if(game == GAME_REACTION) return (uint16)~score;
	if(game == GAME_PONG || game == GAME_TRON) return (score / 100) * 100 + (99 - score % 100);
	return score;
}

uint8 Record_Update(uint8 game, uint16 score)
{
	uint16 old;
	if(game < 1 || game > RECORD_SLOTS) return 0;
	/* A zero score is no achievement (in Reaction 0 never occurs). */
	if(score == 0) return 0;
	old = records[game-1];
	if(old != RECORD_NONE && Record_Key(game, score) <= Record_Key(game, old)) return 0;
	records[game-1] = score;
	Save_Write();
	return 1;
}
