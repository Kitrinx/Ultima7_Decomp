/* Serpent Isle SI.EXE, resident segment 20 (file offsets 0x01363a to 0x01383c, 514 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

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

#define TYPE_CLASS(r) (gItemTypeInfo[(r).type()].typeClass)
#define IS_CLASS(r, f) ((unsigned char) (TYPE_CLASS(r) == (f)))
#define HAS_TYPE_CLASS(r) ((unsigned char) !IS_CLASS(r, TYPE_CLASS_NONE))
#define IS_NPC(r) ((unsigned char) ((ItemTypeClassFlags[TYPE_CLASS(r)] & CLASS_NPC) != 0))
#define NPC_FLAG(n, bit) ((unsigned char) (((n)->status & (bit)) != 0))
#define INFO_FLAG(v, bit) ((unsigned char) ((v).flags & (bit)))

void far DetachItem(int item)
{
	objref r = item;

	if (HAS_TYPE_CLASS(r) && !IS_CLASS(r, TYPE_CLASS_BUILDING)) {
		ActionQueue.remove(item, 0, 1);
		if (ItemSpritesChanged)
			SpriteManager_stopItemSprites(&gSpriteManager, item, 0);
		if (ActiveMissiles)
			CheckMissilesForItem(r);
		if (IS_NPC(r) && !NPC_FLAG(GetNpcBufferForIbo(&NPCRef(r.off)), NPC_DEAD))
			RemoveFromCombat(NPCRef(r.off));
	}
}

void far SendNPCToLunch(NPCRef npc)
{
	Coord x, y;
	ItemInfo info;

	if (!IS_NPC(npc)) {
		CheatPrintfWait("ERROR: lunch non-sentient");
		return;
	}
	DetachItem(npc.off);
	info = GetItemZAndStuff(&npc);
	if (INFO_FLAG(info, 8))  /* temporary */
		Item_delete(&npc);
	else {
		x = GenerateRandomIntegerInRange(44) + 130;
		y = GenerateRandomIntegerInRange(27) + 35;
		Item_move(&npc, x, y, 0);
	}
}
