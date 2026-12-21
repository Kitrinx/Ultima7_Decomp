#ifndef ARMOR_H
#define ARMOR_H

#include "lowlevel.h"
#include "makemojo.h"

/* One ARMOR.DAT record. */
struct ArmorRecord {
	int type;
	char protection;
	unsigned char unusedByte, immunities;
	char unusedTail[5];
	unsigned char immuneTo(unsigned char kind) { return (immunities >> kind) & 1; }
};
struct ShapeLookup;

/* Armor records: 10-byte records in voodoo memory, the last one read kept in current. */
struct ArmorTable {
	long base;
	char current[10];
	long cached, count;
	ArmorTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	ArmorRecord *get(long n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 10, 10);
			cached = n;
		}
		return (ArmorRecord *)current;
	}
	void read(long n, ArmorRecord *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 10, 10);
	}
};

extern char ArmorFileName[];
extern ArmorTable ArmorRecords;
extern unsigned char ArmorCount;
extern ShapeLookup ArmorLookup;

/* An index into ArmorRecords; 0 is no armor. */
struct ArmorRef {
	int index;
	ArmorRef() {}
	ArmorRef(int n) { index = n; }
	unsigned char isNull() { return index == 0; }
	ArmorRecord *operator->() { return ArmorRecords.get(index); }
};

#endif
