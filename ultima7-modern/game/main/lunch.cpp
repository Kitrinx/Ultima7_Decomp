/* Serpent Isle SI.EXE, resident segment 20 (file offsets 0x01363a to 0x01383c, 514 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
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
#include "item.h"
#include "rules.h"

#define TYPE_CLASS(r) (ShapeInfo((r).type())->typeClass)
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

void SendNPCToLunch(NPCRef npc)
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
		x = GenerateRandomIntegerInRange(OffMapWidth()) + OffMapX();
		y = GenerateRandomIntegerInRange(OffMapHeight()) + OffMapY();
		Item_move(&npc, x, y, 0);
	}
}
