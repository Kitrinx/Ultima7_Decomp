#ifndef AMMO_H
#define AMMO_H

#include "lowlevel.h"
#include "makemojo.h"

struct ShapeLookup;

/* One AMMO.DAT record. */
struct AmmoRecord {
	int type;
	int family;
	int projectile;
	char damage;
	unsigned lucky : 1, autoHit : 1, returns : 1, passesBlockers : 1, removeOnStop : 1, keepOnStop : 1, explodes : 1,
		unusedFlag : 1;
	unsigned char unusedByte;
	unsigned unusedBits : 4, damageType : 4;
	unsigned sleep : 1, charm : 1, curse : 1, poison : 1, paralyze : 1, drainMana : 1, drainHealth : 1,
		noDamage : 1;
	char unusedTail[2];
};

/* Ammunition records: 13-byte records in voodoo memory, the last one read kept in current. */
struct AmmoTable {
	long base;
	char current[13];
	long cached, count;
	AmmoTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	AmmoRecord *get(long n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 13, 13);
			cached = n;
		}
		return (AmmoRecord *)current;
	}
	void read(long n, AmmoRecord *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 13, 13);
	}
};

extern char AmmoFileName[];
extern AmmoTable AmmoRecords;
extern unsigned char AmmoCount;
extern ShapeLookup AmmoLookup;

/* An index into AmmoRecords; 0 is no ammunition. */
struct AmmoRef {
	int index;
	AmmoRef() {}
	AmmoRef(int n) { index = n; }
	void operator=(int n) { index = n; }
	unsigned char isNull() { return index == 0; }
	AmmoRecord *operator->() { return AmmoRecords.get(index); }
	unsigned char passesBlockers() { return AmmoRecords.get(index)->passesBlockers; }
	unsigned char removeOnStop() { return AmmoRecords.get(index)->removeOnStop; }
	unsigned char keepOnStop() { return AmmoRecords.get(index)->keepOnStop; }
	unsigned char damageType() { return AmmoRecords.get(index)->damageType; }
	unsigned char explodes() { return AmmoRecords.get(index)->explodes; }
	unsigned char sleep() { return AmmoRecords.get(index)->sleep; }
	unsigned char charm() { return AmmoRecords.get(index)->charm; }
	unsigned char curse() { return AmmoRecords.get(index)->curse; }
	unsigned char poison() { return AmmoRecords.get(index)->poison; }
	unsigned char paralyze() { return AmmoRecords.get(index)->paralyze; }
	unsigned char drainMana() { return AmmoRecords.get(index)->drainMana; }
	unsigned char drainHealth() { return AmmoRecords.get(index)->drainHealth; }
	unsigned char noDamage() { return AmmoRecords.get(index)->noDamage; }
};

#endif
