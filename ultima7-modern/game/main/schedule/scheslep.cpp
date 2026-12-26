/* Serpent Isle SI.EXE, overlay segment 266 (file offsets 0x071cb0 to 0x073041, 5009 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "lowlevel.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "random.h"
#include "npcpath.h"
#include "voolook.h"
#include "makemojo.h"
#include "sprite.h"
#include "party.h"
#include "actitem.h"
#include "actqueue.h"
#include "monsters.h"
#include "usehook.h"
#include "script.h"
#include "actutil.h"
#include "missile.h"
#include "search.h"
#include "text.h"
#include "camera.h"
#include "type.h"
#include "combatai.h"
#include "npcref.h"
#include "movepath.h"
#include "schesit.h"
#include "schedule.h"
#include "rules.h"
#include "typelist.h"

/* the bed usecode sends the avatar to */
/* the type of bed the sleeper has chosen */
#define BED_TYPE(p) NPC(p)->scheduleValue

inline uint8_t IsAvatar(objref *p)
{
	return Item_isAvatar(p);
}

/* quality flag bit 0 */
inline uint8_t IsInvisible(objref *p)
{
	return Item_getQualityFlags(p) & QUALITY_INVISIBLE;
}

inline uint8_t SeesInvisible(int16_t monster)
{
	return MonsterRecords.get(monster)->seeInvisible;
}

/*
 * Sleep: find the nearest bed, walk to it and lie down; anyone too big for a bed sleeps on the ground.
 * A sleeper may wake to chase an avatar who comes close, and some kinds of creature cry out or attack.
 * The avatar instead runs the bed's usecode.
 */
void RunSleepSchedule(objref *npc)
{
	Coord x, y;
	int8_t result;
	int16_t z, floorZ;
	uint8_t dir;
	objref chosen;
	int8_t fitsBed;
	uint16_t type;
	int16_t monster;
	int16_t i;
	AreaSearch nearA, nearB, bestA, bestB, blocker, bedTop, bed;

	switch (CUR_SCHED(npc).state) {
	case 0:
		Npc_pushSchedule(npc, WORK_GOTO_SCH_D, -1, -1, 0);
		break;
	case 1:
		if (IsAvatar(npc))
			CUR_SCHED(npc).state++;
		else
			Npc_pushSchedule(npc, WORK_CHECK_AREA, 1, -1, 0);
		break;
	case 2:
		if (IsBlocked(npc)) {
			if (IsAvatar(npc))
				CUR_SCHED(npc).state = 20;
			else
				CUR_SCHED(npc).state++;
		} else
			CUR_SCHED(npc).state = 1;
		break;
	case 3:
		/* pick the nearer of the two bed types and walk to it */
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		z = GetItemZAndStuff(npc).z();
		/* only a sleeper one cell across fits a bed; the bed's frames are searched one at a time */
		if (GetFootprintX(Item_typeFrame(*npc)) == 0 && GetFootprintY(Item_typeFrame(*npc)) == 0)
			fitsBed = 1;
		else
			fitsBed = 0;
		for (i = 0; i < BedFramesSearched(); i++) {
			if (fitsBed) {
				FindNearestItem(&nearA, x, y, 25, 0, TYPE_BED_NS, FIND_ANY_QUALITY, i);
				FindNearestItem(&nearB, x, y, 25, 0, TYPE_BED_EW, FIND_ANY_QUALITY, i);
			} else if (GargoylesUseFutons()) {
				FindNearestItem(&nearA, x, y, 25, 0, TYPE_GARGOYLE_FUTON_NS, FIND_ANY_QUALITY, i);
				FindNearestItem(&nearB, x, y, 25, 0, TYPE_GARGOYLE_FUTON_EW, FIND_ANY_QUALITY, i);
			}
			if (!bestA.found() || GetDistance(x, y, z, Item_getX(nearA.current),
					Item_getY(nearA.current), GetItemZAndStuff(&nearA.current).z()) <
					GetDistance(x, y, z, Item_getX(bestA.current), Item_getY(bestA.current),
					GetItemZAndStuff(&bestA.current).z()))
				bestA = nearA;
			if (!bestB.found() || GetDistance(x, y, z, Item_getX(nearB.current),
					Item_getY(nearB.current), GetItemZAndStuff(&nearB.current).z()) <
					GetDistance(x, y, z, Item_getX(bestB.current), Item_getY(bestB.current),
					GetItemZAndStuff(&bestB.current).z()))
				bestB = nearB;
		}
		if (bestA.found() && !bestB.found())
			BED_TYPE(npc) = fitsBed ? TYPE_BED_NS : TYPE_GARGOYLE_FUTON_NS;
		else if (!bestA.found() && bestB.found())
			BED_TYPE(npc) = fitsBed ? TYPE_BED_EW : TYPE_GARGOYLE_FUTON_EW;
		else if (!bestA.found() && !bestB.found()) {
			CUR_SCHED(npc).state = 10;
			break;
		} else {
			if (Item_greatestDeltaToItem(*npc, bestA.current) <=
					Item_greatestDeltaToItem(*npc, bestB.current))
				BED_TYPE(npc) = fitsBed ? TYPE_BED_NS : TYPE_GARGOYLE_FUTON_NS;
			else
				BED_TYPE(npc) = fitsBed ? TYPE_BED_EW : TYPE_GARGOYLE_FUTON_EW;
		}
		chosen = BED_TYPE(npc) == TYPE_BED_NS
			|| BED_TYPE(npc) == TYPE_GARGOYLE_FUTON_NS ? bestA.current.off : bestB.current.off;
		if (UseSpotFinder.findUseSpot(npc, chosen, &x.value, &y.value, &z, &dir, -1)) {
			result = StartPath(*npc, x, y, z, 100, DiscardedPathLength, 0);
			NPC(npc)->direction = dir;
			if (result == 0) {
				CUR_SCHED(npc).state++;
				break;
			}
		} else {
			/* nowhere to sleep: the avatar rejoins the party, anyone else loiters */
			if (IsAvatar(npc))
				SetPartyWorkType(WORK_FOLLOW_AVT);
			else {
				Npc_setSchedule(npc, WORK_LOITER);
				CUR_SCHED(npc).state = 1;
			}
			break;
		}
		if (result == 2) {
			if (IsAvatar(npc))
				SetPartyWorkType(WORK_FOLLOW_AVT);
			else {
				Npc_setSchedule(npc, WORK_LOITER);
				CUR_SCHED(npc).state = 1;
			}
		}
		break;
	case 4:
		ContinueScheduleWalk(npc);
		break;
	case 5:
		PostScheduleScript(npc, MakeScript(SCRIPT_FACE, NPC(npc)->direction + 48, SCRIPT_END));
		break;
	case 6:
		/* arrived: climb into the bed unless something lies on it */
		if (GetFootprintX(Item_typeFrame(*npc)) == 0 && GetFootprintY(Item_typeFrame(*npc)) == 0)
			fitsBed = 1;
		else
			fitsBed = 0;
		floorZ = z = GetItemZAndStuff(npc).z();
		if (fitsBed)
			z++;
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		if (fitsBed)
			FindNearestItemInZRange(&bedTop, x, y, 5, 0, BED_TYPE(npc), FIND_ANY_QUALITY, FIND_ANY_FRAME, z, z);
		FindNearestItemInZRange(&bed, x, y, 5, 0, BED_TYPE(npc), FIND_ANY_QUALITY, FIND_ANY_FRAME, floorZ, floorZ);
		x = Item_getX(bed.current);
		y = Item_getY(bed.current);
		FindItemInArea(&blocker, x, y, x, y, FIND_NPC, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME, z, z);
		if (blocker.found() || !bed.found() || IsBlocked(npc)) {
			if (IsAvatar(npc))
				SetPartyWorkType(WORK_FOLLOW_AVT);
			else {
				Npc_setSchedule(npc, WORK_LOITER);
				CUR_SCHED(npc).state = 1;
			}
			break;
		}
		if (fitsBed && bedTop.found() && bedTop.current.frame() & 1)
			Item_setFrame(&bedTop.current, bedTop.current.frame() + 1);
		if (bed.current.type() == TYPE_BED_NS && bed.current.frame() == 17)
			Item_move(npc, x + 1, y, z);
		else
			Item_move(npc, x, y, z);
		/* lie along the bed */
		if (BED_TYPE(npc) == TYPE_BED_NS || BED_TYPE(npc) == TYPE_GARGOYLE_FUTON_NS)
			NPC(npc)->changeFlags(NPC_FACING_MASK, 0);
		else
			NPC(npc)->changeFlags(NPC_FACING_MASK, 6);
		ActionQueue.run(ActionQueue.add(*npc, MakeScript(SCRIPT_LIE_FRAME, SCRIPT_END)));
		if (IsAvatar(npc)) {
			DrawWorld(&gCamera);
			RunUsable(1, bed.current, UsecodeHook(HOOK_BED));
			NPC(npc)->changeFlags(NPC_ASLEEP, 0);
			Npc_setSchedule(npc, WORK_FOLLOW_AVT);
			CUR_SCHED(npc).state = 1;
		} else
			NPC(npc)->changeFlags(0, NPC_ASLEEP);
		/* state 8 never wakes */
		if (IsDeepSleepingSpirit(npc->type()))
			CUR_SCHED(npc).state = 8;
		else
			CUR_SCHED(npc).state++;
		break;
	case 7: {
		/* asleep: now and then, the brighter the more often, wake to chase a visible avatar nearby */
		int16_t roll = GenerateRandomIntegerInRange(750);  /* Borland rolled before reading intelligence. */
		if (roll < Npc_getIntelligence(npc) && !IsAvatar(npc) &&
				!NeverWoken(Item_getNpcNumber(npc)) &&
				Item_greatestDeltaToItem(*npc, AvatarRef) <= 15 && HasLineOfFire(*npc, AvatarRef)) {
			monster = GetMonsterNumber(*npc);
			if (!IsInvisible(&AvatarRef) || SeesInvisible(monster)) {
				type = npc->type();
				Npc_setSchedule(npc, WORK_SLEEP);
				if ((uint16_t) Item_getNpcNumber(npc) < FIRST_MONSTER_NUMBER)
					CUR_SCHED(npc).state = 255;
				WakeUpNpc(npc);
				if (!(MonsterRecords.get(monster)->extraFlags & 0x20)) {
					switch (HasSiCreatureBarks() ? npc->type() : 0) {
					case TYPE_GOBLIN:
					case TYPE_GOBLIN_KING:
					case TYPE_IL_GOBLIN:
					case TYPE_M_GOBLIN:
					case TYPE_F_GOBLIN:
						/* "Traf lagar!" */
						SpriteManager_barkOnItem(&gSpriteManager, *npc, GetGameText(1, 202), 3, 15, 0);
						break;
					case TYPE_GWANICHR:
					case TYPE_GWANI:
					case TYPE_GWANI_CHILD:
						/* "Grrrr..." or "Gaarrrrr!" */
						SpriteManager_barkOnItem(&gSpriteManager, *npc,
							GetGameText(1, GenerateRandomIntegerInRange(2) + 234), 3, 15, 0);
						if (GetAlignment(npc) == ALIGNMENT_EVIL) {
							Npc_pushSchedule(npc, WORK_COMBAT, -1, -1, 0);
							CUR_SCHED(npc).state = 1;
							Npc_setTarget((NPCRef *) npc, Item_getNpcNumber(&AvatarRef), 1);
						}
						break;
					case TYPE_XENKA_NPC:
					case TYPE_MONK:
						/* NPCs 208, 210 and 214 wake without a word */
						if (Item_getNpcNumber(npc) == 208 || Item_getNpcNumber(npc) == 210 ||
								Item_getNpcNumber(npc) == 214)
							break;
						SpriteManager_barkOnItem(&gSpriteManager, *npc,
							GetGameText(1, GenerateRandomIntegerInRange(6) + 149), 3, 15, 0);
						break;
					case TYPE_GARGOYLE_KING:
					case TYPE_WINGLESS_GARGOYLE:
						/* turn hostile and attack: "To attack!" and two more */
						NPC(npc)->setAlignment(ALIGNMENT_EVIL);
						Npc_pushSchedule(npc, WORK_COMBAT, -1, -1, 0);
						CUR_SCHED(npc).state = 1;
						Npc_setTarget((NPCRef *) npc, Item_getNpcNumber(&AvatarRef), 1);
						SpriteManager_barkOnItem(&gSpriteManager, *npc,
							GetGameText(1, GenerateRandomIntegerInRange(3) + 231), 3, 15, 0);
						return;
					default:
						/* "What was that noise?", "Who goes there?" and four more */
						SpriteManager_barkOnItem(&gSpriteManager, *npc,
							GetGameText(1, GenerateRandomIntegerInRange(6) + 149), 3, 15, 0);
					}
				}
				Npc_pushSchedule(npc, WORK_HOUND, -1, -1, 0);
				CUR_SCHED(npc).state = 1;
			}
		}
		break;
	}
	case 10:
		/* no bed: sleep on the ground */
		PostScheduleScript(npc, MakeScript(SCRIPT_LIE_FRAME, SCRIPT_END));
		if (!IsAvatar(npc))
			NPC(npc)->changeFlags(0, NPC_ASLEEP);
		break;
	case 20:
		/* the avatar walks to the bed usecode chose */
		if (UseSpotFinder.findUseSpot(npc, NapBed, &x.value, &y.value, &z, &dir, -1)) {
			result = StartPath(*npc, x, y, z, 100, DiscardedPathLength, 0);
			NPC(npc)->direction = dir;
		} else {
			SetPartyWorkType(WORK_FOLLOW_AVT);
			break;
		}
		if (result == 0) {
			BED_TYPE(npc) = objref(NapBed).type();
			CUR_SCHED(npc).state++;
		} else if (result == 2)
			SetPartyWorkType(WORK_FOLLOW_AVT);
		break;
	case 21:
		CUR_SCHED(npc).state = 4;
		break;
	}
}
