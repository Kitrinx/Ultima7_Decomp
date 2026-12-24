/* Serpent Isle SI.EXE, resident segment 38 (file offsets 0x01c57b to 0x01d2f6, 3451 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include <new>
#include "lowlevel.h"
#include "activity.h"
#include "dosio.h"
#include "item.h"
#include "voolook.h"
#include "easyfile.h"
#include "u7manage.h"
#include "datanode.h"
#include "sche.h"
#include "itembuf.h"
#include "makemojo.h"
#include "monsters.h"
#include "combmode.h"
#include "wihh.h"
#include "sprite.h"
#include "combat.h"
#include "combatai.h"
#include "eggspawn.h"
#include "party.h"
#include "u7sound.h"
#include "random.h"
#include "actqueue.h"
#include "npcpath.h"
#include "text.h"
#include "npcref.h"
#include "mapview.h"
#include "crime.h"
#include "u7npc.h"
#include "equip.h"
#include "voonpc.h"
#include "actitem.h"
#include "worldpal.h"
#include "rules.h"
#include "typelist.h"
#define NPC_FLAG(r, mask) ((uint8_t)((NPC(r)->status & (mask)) != 0))
#define VISIBLE(r) ((int8_t)(GetItemKind(r) == LOCATION_OFF_MAP) ? 0 : IsItemInCellWindow((r)->off))

/* IsInCombat on a copy of the reference. */
inline uint8_t IsFighting(NPCRef r)
{
	NPCRef *p = &r;
	return NPC(p)->workType == WORK_COMBAT && IsOnOutermostSchedule(p);
}

/* The U7NBUF.DAT file in a saved game: every NPC buffer and equip list. */
char *const U7NBufFileName = "U7NBUF.DAT";
NpcSaver NpcBufferFile;

void Npc_runSchedule(objref *who)
{
	if (CUR_SCHED(who).kind <= 0)
		return;
	if (CUR_SCHED(who).kind >= 53)
		return;
	if (WorkTypeHandlers[CUR_SCHED(who).kind] == 0)
		return;

	int16_t x = Item_getX(*who);
	int16_t y = Item_getY(*who);
	int16_t type = who->type();
	if (HasGoblinCamp() && (type == TYPE_F_GOBLIN || type == TYPE_GOBLIN_KING || type == TYPE_GOBLIN
		|| type == TYPE_IL_GOBLIN || type == TYPE_M_GOBLIN) &&
		!IsNpcUnconscious(who) && x > 576 && x < 832 && y > 1200 && y < 1536) {
		if (!GameScreen.isDark()) {
			if (Item_greatestDeltaToItem(*who, AvatarRef) < 20) {
				Npc_setSchedule(who, WORK_COMBAT);
				CUR_SCHED(who).state = 1;
				Npc_setTarget(&NPCRef(*who), Item_getNpcNumber(&AvatarRef), 1);
				SpriteManager_barkOnItem(&gSpriteManager, who->off,
					GetGameText(1, GenerateRandomIntegerInRange(2) + 198), 5, 15, 0);
				CombatGroups.callGuards(1);
				return;
			}
		} else {
			if (Item_greatestDeltaToItem(*who, AvatarRef) < 5) {
				Npc_setSchedule(who, WORK_COMBAT);
				CUR_SCHED(who).state = 1;
				Npc_setTarget(&NPCRef(*who), Item_getNpcNumber(&AvatarRef), 1);
				SpriteManager_barkOnItem(&gSpriteManager, who->off,
					GetGameText(1, 198), 5, 15, 0);
				CombatGroups.callGuards(1);
				return;
			}
		}
	}
	objref ref;
	ref = objref(who->off);
	(*WorkTypeHandlers[CUR_SCHED(who).kind])(&ref);
}

void Npc_clearTargets(objref *who)
{
	GetNpcBufferForIbo(who)->primaryTarget = -1;
	GetNpcBufferForIbo(who)->secondaryTarget = -1;
	GetNpcBufferForIbo(who)->oppressor = -1;
}

/* Starts a new work type: resets the schedule stack, picks the attack mode (party members keep
 * theirs), and on entering combat readies a weapon, may bark a battle cry and starts battle music. */
void Npc_setSchedule(objref *who, int8_t activity)
{
	int16_t i, type, grade;
	objref other;
	uint8_t bark;

	if (Item_isAvatar(who)) {
		if (activity == WORK_FOLLOW_AVT)
			ResetPartyFormation();
		AvatarInCombat = activity == WORK_COMBAT;
		if (NPC(who)->workType == WORK_COMBAT && activity == WORK_FOLLOW_AVT && CombatGroups.countEnemies())
			PlayMusic(SoundNumber(MUSIC_RETREAT));
	}
	NPC(who)->iVr[0] = -1;
	NPC(who)->typeFlagsHigh = NPC(who)->typeFlagsHigh & ~NPC_IN_ACTION;
	NPC(who)->currentSchedule = 0;
	CUR_SCHED(who).state = 0;
	CUR_SCHED(who).kind = activity;
	CUR_SCHED(who).x = 0;
	CUR_SCHED(who).y = 0;
	CUR_SCHED(who).counter = 0;
	NPC(who)->scheduleValue = 0;
	NPC(who)->scheduleToggle = 0;
	NPC(who)->typeFlagsHigh = NPC(who)->typeFlagsHigh | NPC_WANTS_PRIMARY;
	if (NPC_FLAG(who, NPC_IN_PARTY) || (uint8_t)(NPC(who)->typeFlagsHigh & NPC_CONJURED)) {
		Item_setQuality(who, NPC(who)->defaultAttackMode);
	} else {
		grade = 0;
		type = MonsterLookup.get(who->type());
		uint8_t behavior = (uint8_t)(MonsterRecords.get(type)->behavior - 1);
		for (; grade < 3; grade++) {
			if (!GenerateRandomIntegerInRange(behavior < 5 ? BehaviorAttackOdds[behavior][grade] : 0))
				break;
		}
		uint8_t mode = behavior < 5 ? BehaviorAttackModes[behavior][grade] : ATTACK_NEAREST;
		Item_setQuality(who, mode);
		NPC(who)->defaultAttackMode = mode;
	}
	Npc_clearTargets(who);
	if (activity == WORK_COMBAT) {
		NPC(who)->typeFlagsHigh = NPC(who)->typeFlagsHigh & ~NPC_BLEEDING;
		NPC(who)->face = 0;
		SelectWeapon(*who, 0, 0);
		if (!Item_isAvatar(who) && RollChance(3)) {
			if (NPC_FLAG(who, NPC_IN_PARTY) || (uint8_t)(NPC(who)->typeFlagsHigh & NPC_CONJURED)) {
				bark = 0;
				for (i = 0; i < NPC_COUNT; i++) {
					GetNpcIbo(&other, i);
					if (other.valid() && VISIBLE(&other) &&
						!NPC_FLAG(&other, NPC_IN_PARTY) && !(uint8_t)(NPC(&other)->typeFlagsHigh & NPC_CONJURED) &&
						NPC(&other)->workType == WORK_COMBAT) {
						bark = 1;
						break;
					}
				}
			} else
				bark = 1;
			int16_t monster = MonsterLookup.get(GetItemType(*who));
		if (bark && !(uint8_t)(MonsterRecords.get(monster)->extraFlags & 0x20)) {
			switch (HasGoblins() ? who->type() : 0) {
			case TYPE_GOBLIN_KING:
			case TYPE_IL_GOBLIN:
			case TYPE_GOBLIN:
			case TYPE_M_GOBLIN:
			case TYPE_F_GOBLIN:
				SpriteManager_barkOnItem(&gSpriteManager, who->off, GetGameText(1, 218), 3, 15, 0);
				break;
			case TYPE_PENGUIN:
				SpriteManager_barkOnItem(&gSpriteManager, who->off, GetGameText(1, 230), 3, 15, 0);
				break;
			default:
				SpriteManager_barkOnItem(&gSpriteManager, who->off,
					GetGameText(1, GenerateRandomIntegerInRange(3) + 57), 3, 15, 0);
				break;
			}
		}
		}
		ActionQueue.remove(who->off, 1, 0);
		if (NPC(who)->workType == WORK_THIEF)
			NPC(who)->setAlignment(ALIGNMENT_EVIL);
		if (!NPC_FLAG(who, NPC_DEAD) && VISIBLE(who) &&
			(GetAlignment(who) == ALIGNMENT_CHAOTIC || GetAlignment(who) == ALIGNMENT_EVIL)) {
			if (!SpecialMusicPlaying)
				PlayMusic(SoundNumber(MUSIC_BATTLE));
			CombatGroups.battleMusic = 1;
		}
	}
	StopPaths(*who);
	NPC(who)->workType = activity;
}

void Npc_pushSchedule(objref *who, int8_t activity, int16_t x, int16_t y, int8_t counter)
{
	NpcBuffer *npc = NPC(who);

	if (npc->currentSchedule == 4) {
		/* DOS wrote a sixth schedule one past the five: its first bytes are food and currentSchedule,
		 * so the rest went to the first slot */
		npc->food = activity;
		npc->currentSchedule = 0;
		npc->schedules[0].x = x;
		npc->schedules[0].y = y;
		npc->schedules[0].counter = counter;
	} else if (npc->currentSchedule < 4) {
		npc->currentSchedule++;
		CUR_SCHED(who).kind = activity;
		CUR_SCHED(who).state = 0;
		CUR_SCHED(who).x = x;
		CUR_SCHED(who).y = y;
		CUR_SCHED(who).counter = counter;
	}
}

void Npc_popSchedule(objref *who, int16_t result)
{
	NPC(who)->result = result;
	if (NPC(who)->currentSchedule > 0) {
		NPC(who)->currentSchedule--;
		if (!IsFighting(*who))
			CUR_SCHED(who).state++;
	}
}

extern "C" void ResetU7npc2Globals(void)
{
	memset((void *)&NpcBufferFile, 0, sizeof(NpcBufferFile));
}

extern "C" void ConstructU7npc2Globals(void)
{
	new (&NpcBufferFile) NpcSaver();
}
