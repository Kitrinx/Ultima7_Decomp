#ifndef EQUIPDAT_H
#define EQUIPDAT_H

#include "lowlevel.h"
#include "makemojo.h"

struct EquipmentList;

/* Creature equipment lists: 60-byte records in voodoo memory, the last one read kept in current. */
struct EquipTable {
	int32_t base;
	char current[60];
	int32_t cached, count;
	EquipTable() { base = 0; cached = -1; count = 0; }
	void load(char *name);
	EquipmentList *get(int32_t n)
	{
		CheckMojoBounds(count, n);
		if (n != cached) {
			CopyLinearToFar(current, base + n * 60, 60);
			cached = n;
		}
		return (EquipmentList *)current;
	}
	void read(int32_t n, EquipmentList *record)
	{
		CheckMojoBounds(count, n);
		CopyLinearToFar(record, base + n * 60, 60);
	}
};

extern char EquipFileName[];
extern EquipTable EquipRecords;
extern uint8_t EquipCount;

#endif
