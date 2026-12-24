/* Serpent Isle SI.EXE, overlay segment 313 (file offsets 0x089d60 to 0x08a223, 1219 bytes).
 * Borland C++ 2.0 -mm -O -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "itemrec.h"
#include "objref.h"
#include "type.h"
#include "npcref.h"
#include "u7npc.h"
#include "coord.h"
#include "gtimer.h"
#include "camera.h"
#include "ucvalue.h"
#include "uclist.h"
#include "actqueue.h"
#include "item.h"
#include "keyring.h"
#include "search.h"
#include "uccomm12.h"
#include "typelist.h"

/* Usecode engine calls: args - 1 is the first argument, ret takes the result. */

/* 0x5c: stop an item's scripts */
void UC_HaltScheduled(Value *args)
{
	int16_t obj = ITEM_ARG(args - 1);
	objref r = obj;

	if (r.valid())
		HaltItemScripts(obj, r == AvatarRef && IsDead(&r) ? 0 : 1);
}

/* 0x3b: the time of day, in three-hour periods */
void UC_GetTime(Value *args, Value *ret)
{
	ret->appendInt((int16_t)GameTime.getHour() / 3);
}

/* 0x2f: whether an item is on screen, and for an NPC, conscious and visible */
void UC_IsNPCNear(Value *args, Value *ret)
{
	int16_t result = 1;
	int16_t obj = ITEM_ARG(args - 1);
	objref target = obj;

	if (target.valid()) {
		if ((int8_t)gCamera.isOnScreen(Item_getX(target), Item_getY(target))) {
			if (target.isNpc() && (NPCRef(target).unconscious() || NPCRef(target).invisible()))
				result = 0;
		} else
			result = 0;
	} else
		result = 0;
	ret->appendInt(result);
}

void UC_CanVisit(Value *args, Value *ret)
{
	int16_t result = 1;
	int16_t obj = ITEM_ARG(args - 1);
	objref target = obj;

	if (!target.valid() || !CanVisit(&target))
		result = 0;
	ret->appendInt(result);
}

void UC_KeyringContains(Value *args, Value *ret)
{
	uint8_t key = ARG(args - 1, 1);

	ret->appendInt(KeyRing.contains(key));
}

void UC_KeyringAdd(Value *args)
{
	uint8_t key = ARG(args - 1, 1);

	KeyRing.add(key);
}

void UC_RemoveItemsInArea(Value *args)
{
	int16_t type = ARG(args - 1, 1);
	int16_t frame = ARG(args - 2, 1);
	Coord x0 = ARG(args - 3, 1);
	Coord y0 = ARG(args - 3, 2);
	Coord x1 = ARG(args - 4, 1);
	Coord y1 = ARG(args - 4, 2);
	objref current;
	AreaSearch search;

	if (type == TYPE_EGG) {
		FindItemInArea(&search, x0, y0, x1, y1, FIND_INCLUDE_HIDDEN, type, FIND_ANY_QUALITY, frame);
		while ((uint8_t)(gItemTypeInfo[search.current.type()].typeClass == TYPE_CLASS_EGG)) {
			if (search.current.frame() == frame) {
				current = search.current;
				FindItem(&search);
				Item_detach(&current);
				ZapDetachedItem(&current);
			}
		}
	} else {
		FindItemInArea(&search, x0, y0, x1, y1, 0, type, FIND_ANY_QUALITY, frame);
		while (search.current.valid()) {
			if (search.current.frame() == frame) {
				current = search.current;
				FindItem(&search);
				Item_detach(&current);
				ZapDetachedItem(&current);
			}
		}
	}
}
