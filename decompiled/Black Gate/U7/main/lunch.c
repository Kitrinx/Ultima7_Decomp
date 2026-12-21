/* Black Gate U7.EXE, resident segment 29 (file offsets 0x018be2 to 0x018de0, 510 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include <dos.h>
#include "iteminfo.h"
#include "itemrec.h"
#include "u7npc.h"
#include "npcref.h"
#include "coord.h"
#include "debug.h"
#include "sprite.h"
#include "actqueue.h"
#include "missile.h"
#include "misstrac.h"
#include "random.h"
#include "type.h"
#include "objref.h"
#include "combatai.h"

extern char far Item_delete(objref *ref);
extern unsigned char far Item_move(objref *, CellCoord, CellCoord);

#define ITEM(off) ((struct ItemRecord far *) MK_FP(ItemBufferSegment, (off)))

#define TYPE(off) (ITEM(off)->typeFrame & 0x3ff)
#define TYPE_CLASS(off) (gItemTypeInfo[TYPE(off)].typeClass)
#define IS_CLASS(off, f) ((unsigned char) (TYPE_CLASS(off) == (f)))

void far DetachItem(int item)
{
	objref r = item;

	if ((unsigned char)!IS_CLASS(r.off, TYPE_CLASS_NONE) && !IS_CLASS(r.off, TYPE_CLASS_BUILDING)) {
		ActionQueue.remove(item, 0, 1);
		if (ItemSpritesChanged)
			SpriteManager_stopItemSprites(&gSpriteManager, item, 0);
		if (ActiveMissiles)
			CheckMissilesForItem(r);
		if (r.isNpc() && !(unsigned char)((NPCRef(r.off).buffer()->status & NPC_DEAD) != 0))
			RemoveFromCombat(NPCRef(r.off));
	}
}

void far SendNPCToLunch(objref npc)
{
	Coord x, y;
	ItemInfo info;

	if (!npc.isNpc()) {
		CheatPrintfWait("ERROR: lunch non-sentient");
		return;
	}
	DetachItem(npc.off);
	info = GetItemZAndStuff(&npc);
	if ((unsigned char)(info.flags & 8))  /* temporary */
		Item_delete(&npc);
	else {
		x = GenerateRandomIntegerInRange(16) + 1440;
		y = GenerateRandomIntegerInRange(16) + 1280;
		Item_move(&npc, x, y);
	}
}
