#ifndef ARMOR_H
#define ARMOR_H

#include "lowlevel.h"
#include "makemojo.h"

/* One ARMOR.DAT record. */
struct ArmorRecord {
	int16_t type;
	int8_t protection;
	uint8_t unusedByte, immunities;
	char unusedTail[5];
	uint8_t immuneTo(uint8_t kind) { return (immunities >> kind) & 1; }
};
static_assert(sizeof(ArmorRecord) == 10, "ArmorRecord is read from a 10-byte file record");
struct ShapeLookup;

/* Armor records: 10-byte records in voodoo memory, the last one read kept in current. */
struct ArmorTable {
	int32_t base;
	char current[10];
	int32_t cached, count;
	ArmorTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	ArmorRecord *get(int32_t n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 10, 10);
			cached = n;
		}
		return (ArmorRecord *)current;
	}
	void read(int32_t n, ArmorRecord *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 10, 10);
	}
};

extern char ArmorFileName[];
extern ArmorTable ArmorRecords;
extern uint8_t ArmorCount;
extern ShapeLookup ArmorLookup;

/* An index into ArmorRecords; 0 is no armor. */
struct ArmorRef {
	int16_t index;
	ArmorRef() {}
	ArmorRef(int16_t n) { index = n; }
	uint8_t isNull() { return index == 0; }
	ArmorRecord *operator->() { return ArmorRecords.get(index); }
};

#endif
