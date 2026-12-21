/* Black Gate U7.EXE, overlay segment 333 (file offsets 0x09ba70 to 0x09bbee, 382 bytes).
 * Borland C++ 2.0 -mm -O -P rebuilds it byte for byte as C++.
 * Folder inferred from Serpent Isle's link groups.
 */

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
void far UC_HaltScheduled(Value *args)
{
	int obj = GetItemRef(GetListNode(args - 1, 1));
	objref r = obj;

	HaltItemScripts(obj, (char)(r == AvatarRef) && (char)((GetNpcBufferForIbo(&r)->status & NPC_DEAD) != 0) ? 0 : 1);
}

/* 0x3b: the time of day, in three-hour periods */
void far UC_GetTime(Value *args, Value *ret)
{
	ret->appendInt((int)GameTime.getHour() / 3);
}

/* 0x2f: whether an item is on screen, and for an NPC, conscious and visible */
void far UC_IsNPCNear(Value *args, Value *ret)
{
	int result = 1;
	int obj = GetItemRef(GetListNode(args - 1, 1));
	objref target = obj;

	if ((char)gCamera.isOnScreen(Item_getX(target), Item_getY(target))) {
		if (target.isNpc() && (NPCRef(target).unconscious()
			|| (unsigned char)(Item_getQualityFlags(&NPCRef(target)) & QUALITY_INVISIBLE)))
			result = 0;
	} else
		result = 0;
	ret->appendInt(result);
}
