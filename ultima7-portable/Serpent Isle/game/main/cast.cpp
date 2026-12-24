/* Serpent Isle SI.EXE, overlay segment 213 (file offsets 0x054160 to 0x054b00, 2464 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "typefram.h"
#include "iteminfo.h"
#include "itemrec.h"
#include "objref.h"
#include "u7npc.h"
#include "barge.h"
#include "cheat.h"
#include "search.h"
#include "usehook.h"
#include "wihh.h"
#include "missile.h"
#include "npcpath.h"
#include "type.h"
#include "npcref.h"
#include "coord.h"
#include "collide.h"
#include "mapview.h"
#include "spell.h"
#include "cast.h"
#include "item.h"
#include "typelist.h"

#define TYPE_CLASS(ref) (gItemTypeInfo[(ref).type()].typeClass)
#define IS_CLASS(ref, n) ((uint8_t)(TYPE_CLASS(ref) == (n)))

extern const uint16_t SpellReagents[];

int16_t SpellCost;
objref ReagentItems[11];

inline int16_t NeedsReagent(int16_t spell, int16_t reagent)
{
	return (1 << reagent) & SpellReagents[spell];
}

inline uint8_t GetMana(objref *npc)
{
	return GetNpcBufferForIbo(npc)->mana & 0x1f;
}

inline void SetMana(objref *npc, uint8_t mana)
{
	GetNpcBufferForIbo(npc)->mana = mana | (GetNpcBufferForIbo(npc)->mana & 0xe0);
}

uint8_t HasQuantityFrames(uint16_t type)
{
	switch (type) {
	case TYPE_MAGIC_BOLT:
	case TYPE_BURST_ARROW:
	case TYPE_MAGIC_ARROW:
	case TYPE_LUCKY_ARROW:
	case TYPE_TSERAMED_ARROW:
	case TYPE_SERPENT_ARROW:
	case TYPE_LOCKPICK:
	case TYPE_GOLD_COINS:
	case TYPE_ARROW:
	case TYPE_BOLT:
	case TYPE_FAWN_MONEY:
	case TYPE_MONITOR_MONEY:
	case TYPE_MOON_MONEY:
		return 1;
	default:
		return 0;
	}
}

void Item_setQuantity(objref item, int16_t quantity, uint8_t keepEmpty)
{
	uint16_t type = item.type();
	if (TYPE_CLASS(item) != TYPE_CLASS_QUANTITY) {
		return;
	}
	int16_t frame = 0;
	if (quantity == 0 && !keepEmpty) {
		if (!IsItemDetached(&item)) {
			Item_delete(&item);
		}
		return;
	}
	Item_storeQuantity(&item, quantity);
	switch (type) {
	case TYPE_MAGIC_BOLT:
	case TYPE_BURST_ARROW:
	case TYPE_MAGIC_ARROW:
	case TYPE_LUCKY_ARROW:
	case TYPE_TSERAMED_ARROW:
	case TYPE_SERPENT_ARROW:
	case TYPE_ARROW:
	case TYPE_BOLT:
		frame = 24;
		/* fall through */
	case TYPE_FAWN_MONEY:
	case TYPE_MONITOR_MONEY:
	case TYPE_MOON_MONEY:
	case TYPE_LOCKPICK:
	case TYPE_GOLD_COINS:
		break;
	default:
		return;
	}
	if (quantity <= 6) {
		frame += quantity - 1;
	} else if (quantity > 6 && quantity <= 12) {
		frame += 6;
	} else {
		frame += 7;
	}
	Item_setFrame(&item, frame);
}

uint8_t CanCastSpell(objref caster, int16_t spell, uint8_t useReagents, uint8_t useMana)
{
	int16_t mana;
	AreaSearch found;
	if (HackMoverEnabled == 0) {
		ReagentCounter supply;
		supply.countReagentsInPossession(NPCRef(caster));
		if (useMana) {
			int16_t circle = spell / 8;
			SpellCost = circle + 1;
			mana = GetMana(&NPCRef(caster));
			if (SpellCost > mana) {
				return 0;
			}
			if (Npc_getLevel(&NPCRef(caster)) < circle) {
				return 0;
			}
		}
		if (useReagents && !HasReagentRing()) {
			for (int16_t reagent = 0; reagent < 11; reagent++) {
				ReagentItems[reagent].off = 0;
				if (NeedsReagent(spell, reagent)) {
					if (FindItemInContainer(&found, caster, 0, TYPE_REAGENT, FIND_ANY_QUALITY, reagent)) {
						ReagentItems[reagent] = found.current;
					} else {
						return 0;
					}
				}
			}
		}
	}
	return 1;
}

uint8_t TryToCastSpell(objref caster, int16_t spell, uint8_t useReagents, uint8_t useMana,
	uint8_t event)
{
	uint8_t savedHack;
	if ((useReagents || useMana) && !HackMoverEnabled) {
		if (!CanCastSpell(caster, spell, useReagents, useMana)) {
			return 0;
		}
		if (useReagents && !HasReagentRing()) {
			for (int16_t reagent = 0; reagent < 11; reagent++) {
				if (ReagentItems[reagent].valid()) {
					int16_t quantity = Item_getQuantity(&ReagentItems[reagent]);
					Item_setQuantity(ReagentItems[reagent], quantity - 1, 0);
				}
			}
		}
		if (useMana)
			SetMana(&NPCRef(caster), GetMana(&NPCRef(caster)) - SpellCost);
	}
	LeaveVehicle();
	savedHack = HackMoverEnabled;
	HackMoverEnabled = 1;
	RunUsable(event, caster.off, spell + 0x640);
	HackMoverEnabled = savedHack;
	CastingFramesLeft = 14;
	return 1;
}

uint8_t HasReagentRing()
{
	objref right = GetItemInSlot(AvatarRef, 8);
	objref left = GetItemInSlot(AvatarRef, 7);
	int16_t rightType = right.type();
	int16_t leftType = left.type();
	int16_t rightFrame = right.frame();
	int16_t leftFrame = left.frame();
	if (rightType == TYPE_MAGIC_RINGS && rightFrame == 3) {
		return 1;
	}
	if (leftType == TYPE_MAGIC_RINGS && leftFrame == 3) {
		return 1;
	}
	return 0;
}

uint8_t CanAvatarReach(objref target, uint8_t ignoreRange)
{
	int16_t x, y;
	int16_t distance;
	int16_t failures;
	int16_t minX, maxX, minY, maxY;
	int16_t z, minZ, maxZ;
	int16_t stepX, stepY, stepZ;
	int16_t targetZ, avatarZ;

	if (HackMoverEnabled != 0 || ignoreRange != 0 || IS_CLASS(target, TYPE_CLASS_HUMAN)) {
		return 1;
	}
	failures = 0;
	stepX = 1;
	stepY = 1;
	stepZ = 1;
	targetZ = Item_getZ(&target);
	avatarZ = Item_getZ(&AvatarRef);
	minZ = targetZ - gItemTypeInfo[AvatarRef.type()].height - 1;
	if (minZ < 0) {
		minZ = 0;
	}
	maxZ = targetZ + gItemTypeInfo[target.type()].height + 1;
	if (maxZ > CeilingZ) {
		maxZ = CeilingZ;
	}
	if (avatarZ > targetZ) {
		int16_t swap = minZ;
		minZ = maxZ;
		maxZ = swap;
		stepZ = -1;
	}
	minX = Item_getX(target) - GetFootprintX(target.ptr()->getTypeFrame()) - 3;
	maxX = Item_getX(target) + 3;
	if (Item_getX(AvatarRef) >= Item_getX(target)) {
		int16_t swap = minX;
		minX = maxX;
		maxX = swap;
		stepX = -1;
	}
	minY = Item_getY(target) - GetFootprintY(target.ptr()->getTypeFrame()) - 3;
	maxY = Item_getY(target) + 3;
	if (Item_getY(AvatarRef) >= Item_getY(target)) {
		int16_t swap = minY;
		minY = maxY;
		maxY = swap;
		stepY = -1;
	}
	for (x = minX; stepX == 1 ? x <= maxX : x >= maxX; x += stepX) {
		for (y = minY; stepY == 1 ? y <= maxY : y >= maxY; y += stepY) {
			for (z = minZ; stepZ == 1 ? z <= maxZ : z >= maxZ; z += stepZ) {
				if (!IsTypeSupportedAt(x, y, z, AvatarRef.ptr()->getTypeFrame())) {
					continue;
				}
				if (IsTypeBlockedAt(x, y, z, AvatarRef.ptr()->getTypeFrame())) {
					continue;
				}
				if (HasLineOfFireToCoords(target, x, y, z + 2)) {
					distance = 999;
					if (CanFindPath(AvatarRef, x, y, z, &distance, 30)) {
						return 1;
					}
					if (distance < 999) {
						failures++;
					}
				}
				if (failures > 14) {
					return 0;
				}
			}
		}
	}
	return 0;
}

extern "C" void ResetCastGlobals(void)
{
	SpellCost = 0;
	memset(ReagentItems, 0, sizeof(ReagentItems));
}
