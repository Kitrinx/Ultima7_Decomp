#ifndef EQUIPDAT_H
#define EQUIPDAT_H

#include "lowlevel.h"
#include "makemojo.h"

struct EquipmentList;

/* Creature equipment lists: 60-byte records in voodoo memory, the last one read kept in current. */
struct EquipTable {
	long base;
	char current[60];
	long cached, count;
	EquipTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	EquipmentList *get(long n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 60, 60);
			cached = n;
		}
		return (EquipmentList *)current;
	}
	void read(long n, EquipmentList *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 60, 60);
	}
};

extern char EquipFileName[];
extern EquipTable EquipRecords;
extern unsigned char EquipCount;

#endif
