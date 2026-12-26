#ifndef EQUIP_H
#define EQUIP_H

#include "lowlevel.h"
#include "makemojo.h"

/* A linear address in voodoo memory; adding an offset gives another address. */
struct MemoryAddress {
	int32_t address;
	MemoryAddress operator+(int32_t n)
	{
		MemoryAddress r;
		r.address = address + n;
		return r;
	}
	operator int32_t() { return address; }
};

struct ItemId;
#include "typefram.h"
#include "objref.h"

extern MemoryAddress EquipList;

void QueueUnequipScript(ItemId item);
uint8_t HasEquipUsecode(objref item);
void InitEquipment(void);
void MoveBgCloaksToCape(void);
uint8_t EquipItem(ItemId item, ItemId wearer, uint8_t slot, uint8_t combine);
void RunEquipUsecode(objref item);
uint8_t CanEquipInSlot(objref item, ItemId wearer, uint8_t slot, uint8_t combine);
void UnequipItem(ItemId item);

#endif
