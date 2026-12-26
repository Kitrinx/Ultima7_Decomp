#ifndef EQUIP_H
#define EQUIP_H

#include "lowlevel.h"
#include "makemojo.h"

/* A linear address in voodoo memory; adding an offset gives another address. */
struct MemoryAddress {
	long address;
	MemoryAddress operator+(unsigned n)
	{
		MemoryAddress r;
		r.address = address + n;
		return r;
	}
	operator long() { return address; }
};

struct ItemId;
struct objref;

extern MemoryAddress EquipList;

void QueueUnequipScript(ItemId item);
unsigned char HasEquipUsecode(objref item);
void InitEquipment(void);
unsigned char EquipItem(ItemId item, ItemId wearer, unsigned char slot, unsigned char combine);
void RunEquipUsecode(objref item);
unsigned char CanEquipInSlot(objref item, ItemId wearer, unsigned char slot, unsigned char combine);
void UnequipItem(ItemId item);

#endif
