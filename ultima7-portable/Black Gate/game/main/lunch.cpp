/* Black Gate U7.EXE, resident segment 29 (file offsets 0x018be2 to 0x018de0, 510 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include "u7port.h"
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

extern int8_t Item_delete(objref *ref);
extern uint8_t Item_move(objref *, CellCoord, CellCoord);

#define TYPE_CLASS(r) (gItemTypeInfo[(r).type()].typeClass)
#define IS_CLASS(r, f) ((uint8_t) (TYPE_CLASS(r) == (f)))

void DetachItem(int16_t item)
{
	objref r = item;

	if ((uint8_t)!IS_CLASS(r, TYPE_CLASS_NONE) && !IS_CLASS(r, TYPE_CLASS_BUILDING)) {
		ActionQueue.remove(item, 0, 1);
		if (ItemSpritesChanged)
			SpriteManager_stopItemSprites(&gSpriteManager, item, 0);
		if (ActiveMissiles)
			CheckMissilesForItem(r);
		if (r.isNpc() && !(uint8_t)((NPCRef(r.off).buffer()->status & NPC_DEAD) != 0))
			RemoveFromCombat(NPCRef(r.off));
	}
}

void SendNPCToLunch(objref npc)
{
	Coord x, y;
	ItemInfo info;

	if (!npc.isNpc()) {
		CheatPrintfWait("ERROR: lunch non-sentient");
		return;
	}
	DetachItem(npc.off);
	info = GetItemZAndStuff(&npc);
	if ((uint8_t)(info.flags & 8))  /* temporary */
		Item_delete(&npc);
	else {
		x = GenerateRandomIntegerInRange(16) + 1440;
		y = GenerateRandomIntegerInRange(16) + 1280;
		Item_move(&npc, x, y);
	}
}
