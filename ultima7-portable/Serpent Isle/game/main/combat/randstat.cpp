/* Serpent Isle SI.EXE, overlay segment 360 (file offsets 0x0b4610 to 0x0b54e8, 3800 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "lowlevel.h"
#include "item.h"
#include "voolook.h"
#include "u7npc.h"
#include "debug.h"
#include "makemojo.h"
#include "random.h"
#include "bodies.h"
#include "cast.h"
#include "equip.h"
#include "equipdat.h"
#include "randstat.h"
#include "search.h"
#include "combat.h"
#include "wihh.h"
#include "type.h"
#include "ready.h"
#include "weapons.h"
#include "monsters.h"
#include "npcref.h"
#include "text.h"
#include "typelist.h"

struct EquipmentEntry {
	int16_t type;
	uint8_t chance, count;
	uint8_t rest[2];
};
struct EquipmentList { EquipmentEntry entries[10]; };

void RandomizeCreature(objref ref, TypeFrame &appearance)
{
	MonsterRef index = MonsterLookup.get(appearance.type());
	MonsterRecord record;
	MonsterRecords.read(index, &record);

	/* A full-cache miss draws after both strength rolls. */
	uint8_t strength = (uint8_t)(record.strength < 8
		? GenerateRandomIntegerInRange(record.strength) + GenerateRandomIntegerInRange(record.strength) + 1
		: record.strength + GenerateRandomIntegerInRange(5) + GenerateRandomIntegerInRange(5) - 4);
	NPC(&ref)->strength = (uint8_t)(NPC(&ref)->strength & 0xe0) | strength;
	NPC(&ref)->dexterity = record.dexterity < 8
		? GenerateRandomIntegerInRange(record.dexterity) + GenerateRandomIntegerInRange(record.dexterity) + 1
		: record.dexterity + GenerateRandomIntegerInRange(5) + GenerateRandomIntegerInRange(5) - 4;
	/* Here too both rolls come before the buffer read. */
	uint8_t intelligence = (uint8_t)(record.intelligence < 8
		? GenerateRandomIntegerInRange(record.intelligence) + GenerateRandomIntegerInRange(record.intelligence) + 1
		: record.intelligence + GenerateRandomIntegerInRange(5) + GenerateRandomIntegerInRange(5) - 4);
	NPC(&ref)->intelligence = intelligence | (uint8_t)(NPC(&ref)->intelligence & 0xe0);
	uint8_t combat = (uint8_t)(record.combat < 8
		? GenerateRandomIntegerInRange(record.combat) + GenerateRandomIntegerInRange(record.combat) + 1
		: record.combat + GenerateRandomIntegerInRange(5) + GenerateRandomIntegerInRange(5) - 4);
	NPC(&ref)->combat = combat | (uint8_t)(NPC(&ref)->combat & 0xe0);
	NPC(&ref)->hitPoints = NPC(&ref)->strength & 0x1f;
	Npc_clearMetFlag(&ref);
	Npc_clearNoCastFlag(&ref);
	Npc_setTemperature(&ref, 0);
	Npc_clearFreezeFlag(&ref);
	Npc_setMagic(&ref, 0);
	Npc_clearZombieFlag(&ref);
	Item_setHitPoints(&ref, NPC(&ref)->strength & 0x1f);
	if (record.startInvisible)
		Item_setInvisible(&ref);
	Item_setTemporary(&ref);
	EquipCreature(ref, index);

	if (record.walk)
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags | NPC_WALK;
	else
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags & ~NPC_WALK;
	if (record.swim)
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags | NPC_SWIM;
	else
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags & ~NPC_SWIM;
	if (record.fly)
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags | NPC_FLY;
	else
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags & ~NPC_FLY;
	if (record.ethereal) {
		if ((uint8_t)gItemTypeInfo[ref.type()].solid) {
			CheatPrintfWait(GetGameText(3, 238), Item_getNpcNumber(&ref));
			NPC(&ref)->typeFlags = NPC(&ref)->typeFlags | NPC_FLY;
		} else
			NPC(&ref)->typeFlags = NPC(&ref)->typeFlags | NPC_ETHEREAL;
	} else
		NPC(&ref)->typeFlags = NPC(&ref)->typeFlags & ~NPC_ETHEREAL;
}

void EquipCreatureByType(objref *ref)
{
	int16_t index;
	uint16_t type = objref(ref->off).type();

	CheckMojoBounds(INT32_C(1024), (int32_t)type);
	index = PeekWord(MonsterLookup.addr + type * 2);
	EquipCreature(objref(ref->off), index);
}

uint8_t EquipCreature(objref ref, int16_t monsterIndex)
{
	int16_t type = monsterIndex;
	uint16_t equipment;
	objref item, other;
	uint8_t slot;
	WeaponRef weapon;
	int16_t ammoType;
	int16_t remaining;
	uint8_t madeAny = 0;
	uint8_t handled;
	uint8_t needsContainer = 0;
	EquipmentList list;
	int16_t i;

	equipment = MonsterRecords.get(type)->equipment;
	if (equipment == 0)
		return 0;
	EquipRecords.read(equipment, &list);
	for (i = 0; i < 10; i++) {
		if (list.entries[i].type == 0)
			break;
		if (list.entries[i].type != -1 &&
			GenerateRandomIntegerInRange(100) < list.entries[i].chance) {
			if (CreateItemInContainer(&item, list.entries[i].type, ref)) {
				Item_setTemporary(&item);
				Item_setOkayToTake(&item);
				madeAny = 1;
				handled = 0;
				weapon = WeaponLookup.get(list.entries[i].type);
				if (!weapon.isNull()) {
					ammoType = weapon->ammo;
					if (ammoType == -2) {
						Item_setQuality(&item, list.entries[i].count);
						handled = 1;
					} else if (ammoType != -1 && ammoType != -3) {
						if (CreateItemInContainer(&other, ammoType, ref)) {
							Item_setTemporary(&other);
							Item_setOkayToTake(&other);
							Item_setQuantity(other,
								GenerateRandomIntegerInRange(10) + GenerateRandomIntegerInRange(10) + 2, 0);
						}
					}
				}
				if (!handled) {
					if (Item_hasQuantity(&item)) {
						Item_setQuantity(item, GenerateRandomIntegerInRange(list.entries[i].count) + 1, 0);
					} else {
						if (list.entries[i].type == TYPE_FOOD) {
							Item_setFrame(&item, GetMeatFrame(GetItemType(ref)));
						}
						for (remaining = list.entries[i].count - 1; remaining > 0; remaining--) {
							if (CreateItemInContainer(&item, list.entries[i].type, ref)) {
								Item_setTemporary(&item);
								Item_setOkayToTake(&item);
								if (list.entries[i].type == TYPE_FOOD)
									Item_setFrame(&item, GetMeatFrame(GetItemType(ref)));
							} else {
								break;
							}
						}
					}
				}
				slot = ReadyRecords.get(ReadyLookup.get(list.entries[i].type))->slot;
				if (slot) {
					other = objref(GetItemInSlot(ref, slot));
					if (!other.valid())
						EquipItem(item, ref, slot, 0);
					else if (!(uint8_t)ReadyRecords.get(ReadyLookup.get(list.entries[i].type))->spell)
						needsContainer = 1;
				} else if (!(uint8_t)ReadyRecords.get(ReadyLookup.get(list.entries[i].type))->spell &&
					list.entries[i].type != TYPE_FOOD) {
					needsContainer = 1;
				}
			}
		}
	}
	if (!madeAny)
		return 0;
	SelectWeapon(ref, 0, 0);
	if (needsContainer && !(MonsterRecords.get(type)->extraFlags & 0x20)) {
		int16_t containerType;
		int8_t quality = 0;
		AreaSearch items;
		switch (GenerateRandomIntegerInRange(5)) {
		case 0: containerType = TYPE_CHEST; break;
		case 1: containerType = TYPE_LOCKED_CHEST; quality = 0; break;
		case 2: containerType = TYPE_LOCKED_CHEST; quality = -1; break;
		case 3: containerType = TYPE_BACKPACK; break;
		case 4: containerType = TYPE_BAG; break;
		}
		if (CreateItemInContainer(&item, containerType, ref)) {
			Item_setQuality(&item, quality);
			Item_setTemporary(&item);
			Item_setOkayToTake(&item);
			FindItemInContainer(&items, ref, FIND_UNEQUIPPED | FIND_TOP_LEVEL_ONLY, FIND_ANY_TYPE, FIND_ANY_QUALITY,
				FIND_ANY_FRAME);
			while (items.current.valid()) {
				if (items.current == item ||
					(uint8_t)ReadyRecords.get(ReadyLookup.get(items.current.type()))->spell)
					FindItem(&items);
				else {
					Item_moveIntoContainer(&items.current, item);
					FindItemInContainer(&items, ref, FIND_UNEQUIPPED | FIND_TOP_LEVEL_ONLY, FIND_ANY_TYPE,
						FIND_ANY_QUALITY, FIND_ANY_FRAME);
				}
			}
		}
	}
	return 1;
}
