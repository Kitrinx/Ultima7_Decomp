#ifndef AMMO_H
#define AMMO_H

#include "lowlevel.h"
#include "makemojo.h"

struct ShapeLookup;

/* One AMMO.DAT record. */
struct AmmoRecord {
	int16_t type;
	int16_t family;
	int16_t projectile;
	int8_t damage;
	uint8_t lucky : 1, autoHit : 1, returns : 1, passesBlockers : 1, removeOnStop : 1, keepOnStop : 1, explodes : 1,
		unusedFlag : 1;
	uint8_t unusedByte;
	uint8_t unusedBits : 4, damageType : 4;
	uint8_t sleep : 1, charm : 1, curse : 1, poison : 1, paralyze : 1, drainMana : 1, drainHealth : 1,
		noDamage : 1;
	char unusedTail[2];
};
static_assert(sizeof(AmmoRecord) == 13, "AmmoRecord is read from a 13-byte file record");

/* Ammunition records: 13-byte records in voodoo memory, the last one read kept in current. */
struct AmmoTable {
	int32_t base;
	char current[13];
	int32_t cached, count;
	AmmoTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	AmmoRecord *get(int32_t n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 13, 13);
			cached = n;
		}
		return (AmmoRecord *)current;
	}
	void read(int32_t n, AmmoRecord *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 13, 13);
	}
};

extern char AmmoFileName[];
extern AmmoTable AmmoRecords;
extern uint8_t AmmoCount;
extern ShapeLookup AmmoLookup;

/* An index into AmmoRecords; 0 is no ammunition. */
struct AmmoRef {
	int16_t index;
	AmmoRef() {}
	AmmoRef(int16_t n) { index = n; }
	void operator=(int16_t n) { index = n; }
	uint8_t isNull() { return index == 0; }
	AmmoRecord *operator->() { return AmmoRecords.get(index); }
	uint8_t passesBlockers() { return AmmoRecords.get(index)->passesBlockers; }
	uint8_t removeOnStop() { return AmmoRecords.get(index)->removeOnStop; }
	uint8_t keepOnStop() { return AmmoRecords.get(index)->keepOnStop; }
	uint8_t damageType() { return AmmoRecords.get(index)->damageType; }
	uint8_t explodes() { return AmmoRecords.get(index)->explodes; }
	uint8_t sleep() { return AmmoRecords.get(index)->sleep; }
	uint8_t charm() { return AmmoRecords.get(index)->charm; }
	uint8_t curse() { return AmmoRecords.get(index)->curse; }
	uint8_t poison() { return AmmoRecords.get(index)->poison; }
	uint8_t paralyze() { return AmmoRecords.get(index)->paralyze; }
	uint8_t drainMana() { return AmmoRecords.get(index)->drainMana; }
	uint8_t drainHealth() { return AmmoRecords.get(index)->drainHealth; }
	uint8_t noDamage() { return AmmoRecords.get(index)->noDamage; }
};

#endif
