/* Serpent Isle SI.EXE, overlay segment 363 (file offsets 0x0b58b0 to 0x0b64f8, 3144 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "lowlevel.h"
#include "iteminfo.h"
#include "item.h"
#include "npcref.h"
#include "voolook.h"
#include "u7npc.h"
#include "actqueue.h"
#include "cheat.h"
#include "crime.h"
#include "makemojo.h"
#include "monsters.h"
#include "script.h"
#include "special.h"
#include "random.h"
#include "damage.h"
#include "itemovr1.h"
#include "legalmov.h"
#include "slime.h"
#include "type.h"
#include "coord.h"
#include "collide.h"
#include "search.h"
#include "daze.h"
#include "typelist.h"

inline unsigned char ItemTop(objref *r) { return Item_getZ(r) + gItemTypeInfo[r->type()].height; }

int far SplitCreature(objref ref)
{
	objref created;
	Coord x, y;
	AreaSearch nearby;
	int attempts = 8;

	while (1) {
		int z;

		if ((unsigned char)gItemTypeInfo[ref.type()].multipart && HasEvenCellPlacement(ref.type())) {
			x = Coord((int)Item_getX(ref) - (1 - GenerateRandomIntegerInRange(3)) * 2);
			y = Coord((int)Item_getY(ref) - (1 - GenerateRandomIntegerInRange(3)) * 2);
		} else {
			x = Coord((int)Item_getX(ref) + GenerateRandomIntegerInRange(3) - 1);
			y = Coord((int)Item_getY(ref) + GenerateRandomIntegerInRange(3) - 1);
		}
		attempts--;
		if (attempts < 0)
			return 0;
		if (Item_getX(ref) == x && Item_getY(ref) == y)
			continue;
		if (FindItemInArea(&nearby, x, y, FIND_NPC, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME))
			continue;
		/* z takes the result of the comparison, not the support level */
		if ((z = FindSupportLevel(x, y, ItemTop(&ref), &TypeFrame(ref.ptr()->typeFrame)) > Item_getZ(&ref) + 1) != 0)
			continue;
		if (!CanWalkAt(x, y, z, ref.ptr()->typeFrame))
			continue;
		CloneItem(&ref);
		PlaceItem(&created, x, y, z);
		return created.off;
	}
}

unsigned char far FallToGround(objref ref)
{
	int oldZ = Item_getZ(&ref);
	int newZ;
	Coord x, y;

	Item_getXAndY(ref, &x.value, &y.value);
	Item_detach(&ref);
	newZ = FindSupportLevel(x, y, oldZ, &TypeFrame(ref.ptr()->typeFrame));
	PlaceItem(&ref, x, y, newZ);
	return oldZ != newZ;
}

unsigned char far PutToSleep(NPCRef ref)
{
	if (HasStatus(&ref, NPC_ASLEEP) || HasStatus(&ref, NPC_DEAD) || (PowerAvatar && Item_isAvatar(&ref)))
		return 0;
	MonsterRef monster = MonsterLookup.get(ref.type());
	if ((unsigned char)monster->powerSafe || (unsigned char)monster->sleepSafe)
		return 0;
	if (ref.type() == TYPE_SLIME) {
		LayDown(ref, 0);
	} else {
		Script script;

		ActionQueue.remove(ref.off, 1, 0);
		AppendScriptByte(&script.length, SCRIPT_STAND_FRAME);
		AppendScriptByte(&script.length, SCRIPT_KNEEL_FRAME);
		AppendScriptByte(&script.length, SCRIPT_SFX);
		AppendScriptByte(&script.length, 10);
		AppendScriptByte(&script.length, SCRIPT_LIE_FRAME);
		ActionQueue.add(ref.off, (char *)&script);
	}
	ChangeStatus(&ref, 0, NPC_ASLEEP);
	return 1;
}

void far ApplyCharm(objref *ref, unsigned char mode)
{
	CharmNpc(ref, mode);
}

void far ApplyCurse(NPCRef ref)
{
	if (HasStatus(&ref, NPC_CURSED) || (PowerAvatar && Item_isAvatar(&ref)))
		return;
	MonsterRef monster = MonsterLookup.get(ref.type());
	if ((unsigned char)monster->powerSafe || (unsigned char)monster->curseSafe)
		return;
	ChangeStatus(&ref, 0, NPC_CURSED);
}

unsigned char far ApplyPoison(NPCRef ref)
{
	if (HasStatus(&ref, NPC_POISONED) || (PowerAvatar && Item_isAvatar(&ref)))
		return 0;
	MonsterRef monster = MonsterLookup.get(ref.type());
	if ((unsigned char)monster->poisonSafe)
		return 0;
	ChangeStatus(&ref, 0, NPC_POISONED);
	return 1;
}

void far ApplyParalysis(NPCRef ref)
{
	if (HasStatus(&ref, NPC_PARALYZED) || (PowerAvatar && Item_isAvatar(&ref)))
		return;
	MonsterRef monster = MonsterLookup.get(ref.type());
	if ((unsigned char)monster->powerSafe || (unsigned char)monster->paralysisSafe)
		return;
	ChangeStatus(&ref, 0, NPC_PARALYZED);
	/* a paralyzed flyer falls, and is hurt if it drops */
	if (GetNpcBufferForIbo(&ref)->moving(NPC_FLY)) {
		if (FallToGround(ref))
			ReduceHealth(ref, GenerateRandomIntegerInRange(5) + 1, DAMAGE_NORMAL, 0);
	}
}

void far EndSleep(objref ref)
{
	if (!HasStatus(&ref, NPC_ASLEEP))
		return;
	ActionQueue.remove(ref.off, 1, 0);
	ActionQueue.add(ref.off, (char *)MakeScript(SCRIPT_KNEEL_FRAME, SCRIPT_STAND_FRAME, SCRIPT_END));
	ChangeStatus(&ref, NPC_ASLEEP, 0);
}

void far EndCharm(objref ref)
{
	if (!HasStatus(&ref, NPC_CHARMED))
		return;
	UncharmNpc(&ref);
}

void far EndCurse(NPCRef ref)
{
	if (!HasStatus(&ref, NPC_CURSED))
		return;
	ChangeStatus(&ref, NPC_CURSED, 0);
}

void far EndPoison(NPCRef ref)
{
	if (!HasStatus(&ref, NPC_POISONED))
		return;
	ChangeStatus(&ref, NPC_POISONED, 0);
}

void far EndParalysis(NPCRef ref)
{
	if (!HasStatus(&ref, NPC_PARALYZED))
		return;
	ChangeStatus(&ref, NPC_PARALYZED, 0);
}
