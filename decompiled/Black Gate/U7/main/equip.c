/* Black Gate U7.EXE, overlay segment 230 (file offsets 0x06b010 to 0x06bb9e, 2958 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include "objref.h"
#include "lowlevel.h"
#include "dosio.h"
#include "itemrec.h"
#include "iteminfo.h"
#include "npcref.h"
#include "vooalloc.h"
#include "cast.h"
#include "itembuf.h"
#include "itemovr1.h"
#include "makemojo.h"
#include "usehook.h"
#include "wihh.h"
#include "u7npc.h"
#include "type.h"
#include "coord.h"
#include "voolook.h"
#include "equip.h"
#include "ready.h"
#include "item.h"
#include "typelist.h"

#define NUM_EQUIP_SLOTS 12

/* the address of an NPC's equipment slot in the equipment list */
#define EQUIP_SLOT(npc, slot) (EquipList + (npc) * 24 + (slot) * 2)

#define CLASS_FLAGS(p) (ItemTypeClassFlags[gItemTypeInfo[(p).type()].typeClass])
#define IS_NPC(p) ((unsigned char)((CLASS_FLAGS(p) & CLASS_NPC) != 0))
#define HAS_CONTENTS(p) ((unsigned char)(CLASS_FLAGS(p) & CLASS_CONTENTS))

MemoryAddress EquipList;

unsigned char HasEquipUsecode(objref item)
{
	unsigned type;
	if (!item.valid())
		return 0;
	type = item.type();
	switch (type) {
	case TYPE_RING_OF_INVISIBILITY:
	case TYPE_RING_OF_REGENERATION:
	case TYPE_LIGHTSOURCE:
	case TYPE_LIT_LIGHTSOURCE:
	case TYPE_TORCH:
	case TYPE_LIT_TORCH:
		return 1;
	}
	return 0;
}

void InitEquipment(void)
{
	int slots[NUM_EQUIP_SLOTS];
	int i;
	EquipList.address = AllocateVoodooMemory(&VoodooXmsBlock,
		(unsigned)((NpcRecordCount + ExtraNpcRecordCount) * sizeof slots));
	if ((unsigned char)(EquipList.address == 0)) ReportError(0xe901);
	for (i = 0; i < NUM_EQUIP_SLOTS; i++) slots[i] = 0;
	for (i = 0; i < NpcRecordCount + ExtraNpcRecordCount; i++)
		CopyFarToLinear(EquipList + i * sizeof slots, slots, (long)sizeof slots);
}

unsigned char EquipItem(ItemId item, ItemId wearer, unsigned char slot, unsigned char combine)
{
	objref ref, unusedOwner;
	unsigned char occupied = 1;
	int npcNum;
	ref.off = item.off;
	unusedOwner.off = wearer.off;
	npcNum = NPCRef(wearer).number();
	if (npcNum != -1) {
		/* slot 20 takes both hands, 21 both of slots 6 and 7 */
		if (slot == 20)
			occupied = PeekWord(EQUIP_SLOT(npcNum, 1)) != 0 || PeekWord(EQUIP_SLOT(npcNum, 2)) != 0;
		else if (slot == 21)
			occupied = PeekWord(EQUIP_SLOT(npcNum, 6)) != 0 || PeekWord(EQUIP_SLOT(npcNum, 7)) != 0;
		else if (slot <= 12)
			occupied = PeekWord(EQUIP_SLOT(npcNum, slot)) != 0;
		if (occupied) {
			if (combine) {
				objref existing = GetItemInSlot(wearer, slot);
				if (CanStackWith(&existing, item.off)) {
					Item_setQuantity(existing, Item_getQuantity(&ref) + Item_getQuantity(&existing), 0);
					Item_delete(&ref);
					return 1;
				}
			}
			return 0;
		} else {
			if (Item_getContainer(&ref) != wearer.off || (char)(GetItemKind(&ref) == 7)) {
				Item_moveIntoContainer(&ref, wearer.off);
			}
			if (slot == 20) {
				PokeWord(EQUIP_SLOT(npcNum, 1), item.off);
				PokeWord(EQUIP_SLOT(npcNum, 2), item.off);
			} else if (slot == 21) {
				PokeWord(EQUIP_SLOT(npcNum, 6), item.off);
				PokeWord(EQUIP_SLOT(npcNum, 7), item.off);
			} else
				PokeWord(EQUIP_SLOT(npcNum, slot), item.off);
			Item_markEquipped(&ref);
			if (slot == 1 || slot == 20) {
				Item_setWeaponReady(&NPCRef(wearer));
			}
			if (HasEquipUsecode(ref)) RunUsable(5, ref.off, -1);
			return 1;
		}
	}
	return 0;
}

unsigned char CanEquipInSlot(objref item, ItemId wearer, unsigned char slot, unsigned char combine)
{
	unsigned char needed;
	unsigned type = item.type();
	needed = ReadyRecords.get(ReadyLookup.get(type))->slot;
	if (combine) {
		objref existing;
		existing = objref(GetItemInSlot(wearer, slot));
		if (existing.valid()) return CanStackWith(&existing, item);
	}
	/* 551 fire sword, 553 firedoom staff */
	if ((char)gItemTypeInfo[type].light && slot != 1 && slot != 2 && type != TYPE_FIRE_SWORD
		&& type != TYPE_FIREDOOM_STAFF) return 0;
	if (item.type() == TYPE_POWDER_KEG && (slot == 1 || slot == 2)) return 0;
	if ((slot == 1 || slot == 2 || slot == 0) && needed != 20) needed = slot;
	if (slot == 3) {
		if (needed == 1 || needed == 2 || needed == 20)
			return objref(GetItemInSlot(wearer, 3)).valid() ? 0 : 1;
		return 0;
	} else {
		switch (needed) {
		case 0: case 2: case 4: case 5: case 7: case 8: case 9: case 10: case 11:
			if (needed == slot) return objref(GetItemInSlot(wearer, slot)).valid() ? 0 : 1;
			return 0;
		case 1:
			if (slot == 1 || slot == 2) return objref(GetItemInSlot(wearer, slot)).valid() ? 0 : 1;
			return 0;
		case 20:
			if (objref(GetItemInSlot(wearer, 1)).valid() != 0 ||
				objref(GetItemInSlot(wearer, 2)).valid() != 0) return 0;
			if (slot == 1 || slot == 2 || slot == 20) return 1;
			return 0;
		case 6:
			if (slot == 6 || slot == 7) return objref(GetItemInSlot(wearer, slot)).valid() ? 0 : 1;
			return 0;
		case 21:
			if (objref(GetItemInSlot(wearer, 6)).valid() != 0 ||
				objref(GetItemInSlot(wearer, 7)).valid() != 0) return 0;
			if (slot == 6 || slot == 7 || slot == 21) return 1;
			return 0;
		}
	}
	return 0;
}

void UnequipItem(ItemId id)
{
	objref item = id.off;
	objref owner, container;
	if (!item.valid()) return;
	if (!(unsigned char)(GetItemKind(&item) >= 6)) return;
	owner = Item_getContainer(&item);
	Item_moveIntoContainer(&item, owner);
	if (!IS_NPC(owner)) return;
	if (!(unsigned char)((GetNpcBufferForIbo(&NPCRef(owner))->status & NPC_IN_PARTY) != 0)) return;
	container = objref(GetItemInSlot(owner, 0));
	if (!container.valid() || !HAS_CONTENTS(container)) {
		container = objref(GetItemInSlot(owner, 3));
		if (container.valid()) {
			if (!HAS_CONTENTS(container))
				Item_move(&item, Item_getX(owner), Item_getY(owner), Item_getZ(&owner));
			else
				Item_moveIntoContainer(&item, container);
		} else {
			if (CanEquipInSlot(item, NPCRef(owner), 3, 0))
				EquipItem(item, NPCRef(owner), 3, 0);
			else
				Item_move(&item, Item_getX(owner), Item_getY(owner), Item_getZ(&owner));
		}
	} else
		Item_moveIntoContainer(&item, container);
}
