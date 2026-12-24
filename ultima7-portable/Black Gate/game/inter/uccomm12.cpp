/* Black Gate U7.EXE, overlay segment 333 (file offsets 0x09ba70 to 0x09bbee, 382 bytes).
 * Borland C++ 2.0 -mm -O -P rebuilds it byte for byte as C++.
 * Folder inferred from Serpent Isle's link groups.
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

/* Usecode engine calls: args - 1 is the first argument, ret takes the result. */

/* 0x5c: stop an item's scripts */
void UC_HaltScheduled(Value *args)
{
	int16_t obj = GetItemRef(GetListNode(args - 1, 1));
	objref r = obj;

	HaltItemScripts(obj, (int8_t)(r == AvatarRef) && (int8_t)((GetNpcBufferForIbo(&r)->status & NPC_DEAD) != 0) ? 0 : 1);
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
	int16_t obj = GetItemRef(GetListNode(args - 1, 1));
	objref target = obj;

	if ((int8_t)gCamera.isOnScreen(Item_getX(target), Item_getY(target))) {
		if (target.isNpc() && (NPCRef(target).unconscious()
			|| (uint8_t)(Item_getQualityFlags(&NPCRef(target)) & QUALITY_INVISIBLE)))
			result = 0;
	} else
		result = 0;
	ret->appendInt(result);
}
