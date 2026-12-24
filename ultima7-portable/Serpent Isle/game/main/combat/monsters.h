#ifndef MONSTERS_H
#define MONSTERS_H

#include "lowlevel.h"
#include "makemojo.h"

struct ShapeLookup;

/* How a monster fights: the attack mode it picks when it enters combat. */
#define BEHAVIOR_FEARFUL    1   /* 20% nearest, 40% random, 40% flee */
#define BEHAVIOR_PREDATORY  2   /* weakest */
#define BEHAVIOR_AGGRESSIVE 3   /* 50% nearest, 50% random */
#define BEHAVIOR_TACTICAL   4   /* 50% flank, 25% defend, 12.5% weakest, 12.5% strongest */
#define BEHAVIOR_BERSERK    5   /* berserk */

/* One MONSTERS.DAT record. */
struct MonsterRecord {
	int16_t type;
	uint8_t sleepSafe : 1, charmSafe : 1, strength : 6;
	uint8_t curseSafe : 1, paralysisSafe : 1, dexterity : 6;
	uint8_t poisonSafe : 1, intFlag : 1, intelligence : 6;
	uint8_t alignment : 2, combat : 6;
	uint8_t splits : 1, cantDie : 1, powerSafe : 1, deathSafe : 1, armor : 4;
	uint8_t unusedByte;
	uint8_t range : 4, damage : 4;
	uint8_t fly : 1, swim : 1, walk : 1, ethereal : 1, noBody : 1, gazerFlag : 1, startInvisible : 1,
		seeInvisible : 1;
	uint8_t vulnerable, immune;
	uint8_t extraFlags;       /* 0x20 no barks or loot bag, 0x40 no blood */
	uint8_t behavior : 3, unusedBits : 5;
	uint8_t equipment;
	char unusedBytes[2];
	int16_t sound;
	char unusedTail[6];
	int16_t attackSound() { return sound; }
};
static_assert(sizeof(MonsterRecord) == 25, "MonsterRecord is read from a 25-byte file record");

/* Monster records: 25-byte records in voodoo memory, the last one read kept in current. */
struct MonsterTable {
	int32_t base;
	char current[25];
	int32_t cached, count;
	MonsterTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	MonsterRecord *get(int32_t n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 25, 25);
			cached = n;
		}
		return (MonsterRecord *)current;
	}
	void read(int32_t n, MonsterRecord *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 25, 25);
	}
};

extern MonsterTable MonsterRecords;

extern char MonstersFileName[];
extern uint8_t MonsterCount;
extern ShapeLookup MonsterLookup;

/* An index into MonsterRecords; 0 is no monster. */
struct MonsterRef {
	int16_t index;
	MonsterRef() {}
	MonsterRef(int16_t n) { index = n; }
	void operator=(int16_t n) { index = n; }
	operator int16_t() { return index; }
	uint8_t isNull() { return index == 0; }
	MonsterRecord *operator->() { return MonsterRecords.get(index); }
};

#endif
