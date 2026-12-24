/* Black Gate U7.EXE, overlay segment 220 (file offsets 0x05fea0 to 0x060701, 2145 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "lowlevel.h"
#include "activity.h"
#include "iteminfo.h"
#include "item.h"
#include "npcref.h"
#include "voolook.h"
#include "u7npc.h"
#include "combatai.h"
#include "combat.h"
#include "sprite.h"
#include "npcpath.h"
#include "combpick.h"
#include "movepath.h"
#include "random.h"
#include "makemojo.h"
#include "missile.h"
#include "monsters.h"
#include "text.h"
#include "combmode.h"
#include "legalmov.h"
#include "typelist.h"
#include "damage.h"

struct Coord {
	int v;
	Coord() {}
	Coord(int n) { v = n; v = (v + 3072) % 3072; }
	void operator=(const Coord &c) { v = c.v; }
	void operator=(int n) { *this = Coord(n); }
	operator int() { return v; }
};
struct Loc {
	int v;
	Loc() {}
	Loc(Coord &c) { v = c.v; }
};
struct CellCoord : Coord {
	CellCoord(int n) { v = n; v = (v + 3072) % 3072; }
	CellCoord(const Coord &c) { v = c.v; }
	CellCoord(const Loc &l) { v = l.v; }
};
inline unsigned char IsProtecting(objref *p) { return Item_getQuality(p) == ATTACK_PROTECT; }
inline unsigned char IsInGroup(objref *p) { return CombatGroups.leaders[GetAlignment(p)] != -1; }

int SummonTypes[10] = {TYPE_SKELETON, TYPE_HEADLESS, TYPE_HARPIE, TYPE_GHOST, TYPE_CYCLOPS, TYPE_DRAKE,
	TYPE_DRAGON, TYPE_SNAKE, TYPE_INSECTS, TYPE_MONGBAT};
unsigned char SummonCounts[10] = {4, 4, 2, 1, 1, 1, 1, 4, 8, 3};
unsigned char SummonOdds[10] = {50, 65, 69, 73, 77, 81, 85, 89, 95, 100};
extern "C" void far PlaySfx(unsigned char number, int volume, int pan, int flags);
inline unsigned char IsImmuneToFire(int type)
{
	return (MonsterRecords.get(type)->immune >> DAMAGE_FIRE) & 1;
}

unsigned char far IsTargeting(objref *actor, objref other)
{
	if (Item_getNpcNumber(&other) == NPC(actor)->primaryTarget ||
		Item_getNpcNumber(&other) == NPC(actor)->secondaryTarget)
		return 1;
	return 0;
}

void far UseSecondSpot(objref *actor)
{
	NPC(actor)->iVr[0] = NPC(actor)->sVr[0];
	NPC(actor)->iVr[1] = NPC(actor)->sVr[1];
	NPC(actor)->sVr[0] = -1;
}

char far PathToSpot(objref *actor, Loc x, Loc y, int z, int distance)
{
	int result;
	char status = StartPath(*actor, x, y, z, distance, &result, 1);

	if (status != 0)
		return 0;
	if (WalkNPCRoute(*actor, 1) == 2)
		return 0;
	StopPaths(*actor);
	return 1;
}

char far TeleportInCombat(objref *actor, unsigned char fleeing)
{
	Coord originX, originY, x, y, oldX, oldY;
	int z, oldZ, skill;
	objref target;
	int type;
	int attempt;

	GetNpcIbo(&target, GetCombatTarget(actor));
	if (fleeing) {
		originX = Item_getX(*actor);
		originY = Item_getY(*actor);
		z = Item_getZ(actor);
	} else {
		originX = Item_getX(AvatarRef);
		originY = Item_getY(AvatarRef);
		z = Item_getZ(&AvatarRef);
	}
	for (attempt = 0; attempt < 4; attempt++) {
		if (fleeing) {
			x = GenerateRandomIntegerInRange(17) + originX - 8;
			y = GenerateRandomIntegerInRange(9) + originY - 4;
		} else {
			x = GenerateRandomIntegerInRange(35) + originX - 17;
			y = GenerateRandomIntegerInRange(17) + originY - 8;
		}
		if (fleeing && !(Item_greatestDeltaToItem(*actor, target) <
			Item_greatestDeltaToCoords(target, x, y, z)))
			continue;
		if (CanItemMoveTo(x, y, z, *actor) == 0)
			continue;
		if (fleeing == 0 && HasLineOfFireToCoords(target, x, y, z) == 0)
			continue;
		if (StartPath(*actor, x, y, (char)z, 60, DiscardedPathLength, 0) != 0)
			continue;
		StopPaths(*actor);
		skill = Npc_getIntelligence(actor);
		type = GetMonsterNumber(*actor);
		oldX = Item_getX(*actor);
		oldY = Item_getY(*actor);
		oldZ = Item_getZ(actor);
		Item_move(actor, x, y, z);
		if (IsImmuneToFire(type))
			CombatGroups.makeArrivalEffect(oldX, oldY, oldZ, -1, -1);
		else
			CombatGroups.makeArrivalEffect(oldX, oldY, oldZ, skill + 10, skill * 2 + 10);
		SpriteManager_playSpriteForItem(&gSpriteManager, *actor, 0, 0, 0, 0, 1031, 0, -1, 5);
		PlaySfx(43, 255, 64, 0);
		return 1;
	}
	return 0;
}

char far SummonMonsters(objref *actor)
{
	int index, count, roll, side;

	side = GetAlignment(actor);
	roll = GenerateRandomIntegerInRange(100);
	for (index = 0; index < 10; index++) {
		if (SummonOdds[index] > roll)
			break;
	}
	count = SummonCounts[index];
	if (count != 1) {
		if (RollChance(2))
			count += count / 2;
		else
			count -= count / 2;
	}
	objref target;
	GetNpcIbo(&target, GetCombatTarget(actor));
	/* skeletons rise from the ground */
	if (CombatGroups.spawnGroup(SummonTypes[index], side == ALIGNMENT_NEUTRAL ? ALIGNMENT_CHAOTIC : side, count, 0, 10,
		0, 0, SummonTypes[index] == TYPE_SKELETON ? (char)1 : (char)0, target, 0)) {
		SpriteManager_playSpriteForItem(&gSpriteManager, *actor, 0, 0, 0, 0, 1037, 0, -1, 5);
		if (SummonTypes[index] == TYPE_SKELETON)
			PlaySfx(60, 255, 64, 0);
		else
			PlaySfx(67, 255, 64, 0);
	}
	return 1;
}

void far SetAttackMode(NPCRef &actor, char mode)
{
	NPC(&actor)->iVr[0] = -1;
	if (!IsInCombat(&actor)) {
		Npc_setSchedule(&actor, WORK_COMBAT);
		CUR_SCHED(&actor).state = 1;
	}
	if (IsProtecting(&actor) && IsInGroup(&actor))
		ReassignProtector(&actor);
	if (mode == ATTACK_PROTECT) {
		NPC(&actor)->typeFlagsHigh = NPC(&actor)->typeFlagsHigh | NPC_WANTS_PRIMARY;
		if (RollChance(3))
			SpriteManager_barkOnItem(&gSpriteManager, actor,
				GetGameText(1, GenerateRandomIntegerInRange(3) + 52), 5, 15, 0);
	} else if (mode == ATTACK_FLEE)
		SpriteManager_barkOnItem(&gSpriteManager, actor, GetGameText(1, 55), 5, 15, 0);
	CombatGroups.movePoints[Item_getNpcNumber(&actor)] = 0;
	Item_setQuality(&actor, mode);
	RemoveFromCombat(actor);
}

void far SetAttackModeByRef(objref *actor, int mode)
{
	SetAttackMode(*actor, mode);
}
