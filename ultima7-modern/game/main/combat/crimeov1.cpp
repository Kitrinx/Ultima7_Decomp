/* Serpent Isle SI.EXE, overlay segment 355 (file offsets 0x0ae9b0 to 0x0b01d2, 6178 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "lowlevel.h"
#include "activity.h"
#include "iteminfo.h"
#include "item.h"
#include "npcref.h"
#include "coord.h"
#include "voolook.h"
#include "easyfile.h"
#include "chkfile.h"
#include "u7npc.h"
#include "collide.h"
#include "partymov.h"
#include "datanode.h"
#include "makemojo.h"
#include "sprite.h"
#include "combat.h"
#include "actitem.h"
#include "actqueue.h"
#include "actutil.h"
#include "combatai.h"
#include "combmode.h"
#include "missile.h"
#include "monsters.h"
#include "equip.h"
#include "sortitem.h"
#include "text.h"
#include "u7sound.h"
#include "usehook.h"
#include "random.h"
#include "script.h"
#include "legalmov.h"
#include "type.h"
#include "attack.h"
#include "u7ibuf.h"
#include "mapview.h"
#include "crimeov1.h"
#include "rules.h"
#include "typelist.h"

uint8_t CrimeUsecodeOff = 0;     /* never referenced */
#define BARK_TYPE(n) (HasSiCreatureBarks() ? (n).type() : 0)

inline uint8_t IsKindAtLeast(ItemInfo &info, uint8_t value)
{
	return info.kind() >= value;
}
inline uint8_t IsKindAtLeast(ItemInfo &&info, uint8_t value) { return IsKindAtLeast(info, value); }

int16_t Combat::countHostileGuards()
{
	NPCRef npc;
	int16_t i, count;
	count = 0;
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (!HasRegionalGuards()) {
			/* Black Gate counts the guards it spawned */
			if (i >= FIRST_MONSTER_NUMBER && npc.valid() && CanVisit(&npc) && npc.type() == TYPE_GUARD_RED_NEUTRAL &&
				GetAlignment(&npc) == ALIGNMENT_CHAOTIC)
				count++;
		} else if (npc.valid() && Item_greatestDeltaToItem(npc, AvatarRef) < 31 &&
			CUR_SCHED(&npc).kind == WORK_ARREST && GetAlignment(&npc) == ALIGNMENT_CHAOTIC)
			count++;
	}
	return count;
}

void ReportCrime(int16_t thing, int8_t hostile, int8_t runUsable)
{
	NPCRef npc;
	uint8_t noticed, alerted, woken;
	MonsterRef monster;
	objref owner;
	int16_t i;

	noticed = 0;
	alerted = 0;
	if (InDungeon)
		return;
	for (owner = objref(thing); IsKindAtLeast(GetItemZAndStuff(&owner), LOCATION_CONTAINED);
		owner = Item_getContainer(&owner))
		;
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (!(npc.valid() && CanVisit(&npc) &&
			(Item_greatestDeltaToItem(npc, AvatarRef) <= 20 ||
			 owner.valid() && Item_greatestDeltaToItem(npc, owner) <= 20) &&
			!IsInParty(&npc) && !IsInMode(&npc, ATTACK_FLEE) && IsSentient(npc) &&
			GetAlignment(&npc) == ALIGNMENT_NEUTRAL && !(uint8_t)(NPC(&npc)->typeFlagsHigh & NPC_CONJURED) &&
			NPC(&npc)->workType != WORK_WAIT && !IsDeepSleepingSpirit(npc.type())))
			continue;
		if (IsParalyzed(&npc) || HasNoHealth(&npc) || IsDead(&npc))
			continue;
		if (IsAsleep(&npc)) {
			if (NPC(&npc)->workType == WORK_SLEEP && !NeverWoken(i) && RollChance(3))
				woken = 1;
			else
				continue;
		} else
			woken = 0;
		if (!(HasLineOfFire(AvatarRef, npc) || owner.valid() && HasLineOfFire(owner, npc)))
			continue;
		noticed = 1;
		if (woken)
			WakeUpNpc(&npc);
		if ((CUR_SCHED(&npc).kind == WORK_HOUND && RollChance(3)) || NPC(&npc)->workType == WORK_COMBAT) {
			alerted = 1;
			hostile = 1;
		}
		monster.index = GetMonsterNumber(npc);
		if ((uint8_t)(Item_getQualityFlags(&AvatarRef) & QUALITY_INVISIBLE) &&
			!(uint8_t)monster->seeInvisible) {
			switch (BARK_TYPE(npc)) {
			case 478: case 354: case 691: case 725: case 744:
				SpriteManager_barkOnItem(&gSpriteManager, npc,
					GetGameText(1, 200), 3, 15, 0);
				break;
			case 250: case 392:
				if (Item_getNpcNumber(&npc) != 208 && Item_getNpcNumber(&npc) != 210 && Item_getNpcNumber(&npc) != 214)
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, 133), 3, 15, 0);
				break;
			case 298:
				SpriteManager_barkOnItem(&gSpriteManager, npc,
					GetGameText(1, 227), 3, 15, 0);
				break;
			default:
				if (!(monster->extraFlags & 0x20))
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, GenerateRandomIntegerInRange(3) + 133), 3, 15, 0);
			}
			continue;
		}
		if (hostile && !woken) {
			switch (BARK_TYPE(npc)) {
			case 478: case 354: case 691: case 725: case 744:
				SpriteManager_barkOnItem(&gSpriteManager, npc,
					GetGameText(1, 201), 3, 15, 0);
				break;
			case 250: case 392:
				if (Item_getNpcNumber(&npc) != 208 && Item_getNpcNumber(&npc) != 210 && Item_getNpcNumber(&npc) != 214)
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, GenerateRandomIntegerInRange(4) + 236), 3, 15, 0);
				break;
			case 298:
				SpriteManager_barkOnItem(&gSpriteManager, npc,
					GetGameText(1, 229), 3, 15, 0);
				break;
			default:
				if (!(monster->extraFlags & 0x20))
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, GenerateRandomIntegerInRange(3) + 60), 5, 15, 0);
			}
			if (npc.type() != TYPE_MONK && npc.type() != TYPE_XENKA_NPC && NPC(&npc)->workType != WORK_WAIT) {
				Npc_setSchedule(&npc, WORK_COMBAT);
				CUR_SCHED(&npc).state = 1;
				Npc_setTarget(&npc, Item_getNpcNumber(&AvatarRef), 1);
			}
			alerted = 1;
		} else {
			if (woken) {
				switch (BARK_TYPE(npc)) {
				case 478: case 354: case 691: case 725: case 744:
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, 202), 3, 15, 0);
					break;
				case 250: case 392:
					if (Item_getNpcNumber(&npc) != 208 && Item_getNpcNumber(&npc) != 210 &&
						Item_getNpcNumber(&npc) != 214)
						SpriteManager_barkOnItem(&gSpriteManager, npc,
							GetGameText(1, GenerateRandomIntegerInRange(4) + 236), 3, 15, 0);
					break;
				default:
					if (!(monster->extraFlags & 0x20))
						SpriteManager_barkOnItem(&gSpriteManager, npc,
							GetGameText(1, GenerateRandomIntegerInRange(6) + 149), 3, 15, 0);
				}
			} else {
				switch (BARK_TYPE(npc)) {
				case 478: case 354: case 691: case 725: case 744:
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, 203), 3, 15, 0);
					break;
				case 298:
					SpriteManager_barkOnItem(&gSpriteManager, npc,
						GetGameText(1, 228), 3, 15, 0);
					break;
				case 250: case 392:
					if (Item_getNpcNumber(&npc) != 208 && Item_getNpcNumber(&npc) != 210 &&
						Item_getNpcNumber(&npc) != 214)
						SpriteManager_barkOnItem(&gSpriteManager, npc,
							GetGameText(1, GenerateRandomIntegerInRange(4) + 236), 3, 15, 0);
					break;
				default:
					if (!(monster->extraFlags & 0x20))
						SpriteManager_barkOnItem(&gSpriteManager, npc,
							GetGameText(1, GenerateRandomIntegerInRange(3) + 110), 3, 15, 0);
				}
			}
			Npc_setSchedule(&npc, NPC(&npc)->workType);
			if (i < FIRST_MONSTER_NUMBER)
				CUR_SCHED(&npc).state = 0xff;
			if (NPC(&npc)->workType != WORK_WAIT) {
				Npc_pushSchedule(&npc, WORK_HOUND, -1, -1, 0);
				CUR_SCHED(&npc).state = 1;
			}
		}
	}
	if (noticed) {
		if (hostile && alerted)
			CombatGroups.callGuards(0);
	} else if (runUsable)
		PostUsecodeHook(thing, hostile ? HOOK_THEFT : HOOK_SCOLD);
}

/* Black Gate's guards: one to three new ones come for the Avatar. */
static void SpawnGuards(uint8_t quiet)
{
	int16_t count, n;

	if (ArmageddonDone)
		return;
	count = CombatGroups.countHostileGuards();
	n = GenerateRandomIntegerInRange(3) + 1;
	if (n + count > PartySize + 2)
		n = PartySize - count + 2;
	if (n > 0) {
		CombatGroups.spawnGroup(TYPE_GUARD_RED_NEUTRAL, ALIGNMENT_CHAOTIC, n, 0, 10, !quiet, 0, 0, objref(-1), 0);
		if (quiet)
			SetGuardsOnAvatar();
		else if (!SpecialMusicPlaying)
			PlayMusic(SoundNumber(MUSIC_BATTLE));
	}
}

void Combat::callGuards(uint8_t quiet)
{
	int8_t n, count, found = 0;
	NPCRef npc;
	int16_t x, y;

	if (!HasRegionalGuards()) {
		SpawnGuards(quiet);
		return;
	}
	count = CombatGroups.countHostileGuards();
	n = GenerateRandomIntegerInRange(3) + 1;
	GetNpcIbo(&npc, 44);
	if (IsDead(&npc))
		return;
	if (n + count > PartySize + 2)
		n = (int16_t)PartySize - count + 2;
	x = Item_getX(AvatarRef);
	y = Item_getY(AvatarRef);
	if (x > 576 && x < 832 && y > 1200 && y < 1536)
		n = 10;
	if (x > 672 && x < 1136 && y > 2432 && y < 2800)
		n = 4;
	if (n > 0 && ArmageddonDone == 0) {
		GatherRegionalGuards((char *)&found, n, &quiet);
		if (quiet)
			SetGuardsOnAvatar();
		else if (!SpecialMusicPlaying)
			PlayMusic(SoundNumber(MUSIC_BATTLE));
	}
}

void GatherRegionalGuards(char *count, int8_t required, uint8_t *quiet)
{
	int16_t i;
	NPCRef npc;
	int16_t x = Item_getX(AvatarRef);
	int16_t y = Item_getY(AvatarRef);
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (!npc.valid() || Item_greatestDeltaToItem(npc, AvatarRef) > 30 || IsInParty(&npc) || IsDead(&npc))
			continue;
		if (IsAsleep(&npc) && NPC(&npc)->workType == WORK_SLEEP)
			NPC(&npc)->changeFlags(NPC_ASLEEP, 0);
		if (IsRegionalGuard(i, quiet) && CUR_SCHED(&npc).kind != WORK_ARREST) {
			if (*count < required && NPC(&npc)->workType != WORK_WAIT) {
				(*count)++;
				NPC(&npc)->setAlignment(ALIGNMENT_CHAOTIC);
				Npc_setTarget(&npc, Item_getNpcNumber(&AvatarRef), 1);
				Npc_pushSchedule(&npc, WORK_ARREST, -1, -1, 0);
			}
			continue;
		}
		int8_t fight = 0;
		int8_t hostile = 0;
		if (x > 1232 && x < 1392 && y > 2160 && y < 2272 && npc.type() != TYPE_PIKEMAN) {
			fight = 1;
			hostile = 1;
		}
		if (x > 848 && x < 1152 && y > 1632 && y < 1968 && npc.type() != TYPE_FAWN_GUARD) {
			fight = 1;
			if (Item_getNpcNumber(&npc) != 53)
				hostile = 1;
		}
		if (x > 2101 && x < 2496 && y > 1717 && y < 2128) {
			fight = 1;
			if (npc.type() != TYPE_F_GOBLIN && npc.type() != TYPE_M_GOBLIN && npc.type() != TYPE_M_AUTOMATON)
				hostile = 1;
		}
		if (x > 1941 && x < 2112 && y > 1288 && y < 1392 && i == 35) {
			Npc_setSchedule(&npc, WORK_LAB);
			CUR_SCHED(&npc).state = 1;
			CombatGroups.spawnGroup(TYPE_SKELETON, ALIGNMENT_CHAOTIC, required, 0, 10, 1, 0, 0, objref(-1), 0);
			PlaySfx(39, 255, 64);
		}
		if (fight) {
			Npc_setSchedule(&npc, WORK_COMBAT);
			CUR_SCHED(&npc).state = 1;
			Npc_setTarget(&npc, Item_getNpcNumber(&AvatarRef), 1);
		}
		if (hostile) {
			SetAttackMode(npc, ATTACK_FLEE);
			NPC(&npc)->oppressor = Item_getNpcNumber(&AvatarRef);
		}
	}
	if (*count < required &&
		((x > 848 && x < 1152 && y > 1632 && y < 1968) ||
		 (x > 2101 && x < 2496 && y > 1717 && y < 2128) ||
		 (x > 672 && x < 1136 && y > 2432 && y < 2800))) {
		uint8_t script[128];
		script[0] = 1;
		AppendScriptByte(script, SCRIPT_NO_HALT);
		AppendScriptByte(script, SCRIPT_USECODE);
		int16_t action = required - *count + 30000;
		if (!*quiet)
			action += 100;
		AppendScriptWord(script, action);
		ActionQueue.add(80, AvatarRef, (char *)script);
	}
}

uint8_t IsRegionalGuard(int16_t number, uint8_t *quiet)
{
	NPCRef npc;
	GetNpcIbo(&npc, number);
	int16_t x = Item_getX(AvatarRef);
	int16_t y = Item_getY(AvatarRef);
	if (x > 848 && x < 1152 && y > 1632 && y < 1968 &&
		(npc.type() == TYPE_FAWN_GUARD || Item_getNpcNumber(&npc) == 53))
		return 1;
	if (x > 973 && x < 1184 && y > 821 && y < 896) {
		*quiet = 1;
		if (npc.type() == TYPE_GWANI)
			return 1;
	}
	if (x > 1232 && x < 1392 && y > 2160 && y < 2272 && npc.type() == TYPE_PIKEMAN)
		return 1;
	if (x > 672 && x < 1136 && y > 2432 && y < 2800) {
		NPCRef namedGuard;
		GetNpcIbo(&namedGuard, 263);
		if (npc.type() != TYPE_CANTRA)
			return 1;
	}
	if (x > 2101 && x < 2496 && y > 1717 && y < 2128 &&
		(npc.type() == TYPE_M_RANGER || npc.type() == TYPE_F_RANGER))
		return 1;
	if (x > 517 && x < 704 && y > 512 && y < 672) {
		*quiet = 1;
		if (npc.type() == TYPE_PENGUIN)
			return 1;
	}
	if (x > 1941 && x < 2112 && y > 1288 && y < 1392) {
		if (number == 36)
			return 1;
		if (npc.type() == TYPE_SKELETON)
			return 1;
	}
	return 0;
}

void SpawnRegionalGuards(objref *origin, uint16_t action)
{
	int16_t x = Item_getX(*origin);
	int16_t y = Item_getY(*origin);
	int8_t hostile, count;
	hostile = 0;
	count = action - 30000;
	if (count > 100) {
		count -= 100;
		hostile = 1;
	}
	if (x > 2101 && x < 2496 && y > 1717 && y < 2128)
		CombatGroups.spawnGroup(TYPE_M_RANGER, ALIGNMENT_CHAOTIC, count, 0, 10, hostile, 0, 0, objref(-1), 0);
	else if (x > 848 && x < 1152 && y > 1632 && y < 1968)
		CombatGroups.spawnGroup(TYPE_FAWN_GUARD, ALIGNMENT_CHAOTIC, count, 0, 10, hostile, 0, 0, objref(-1), 0);
	else if (x > 672 && x < 1136 && y > 2432 && y < 2800)
		CombatGroups.spawnGroup(TYPE_PIKEMAN, ALIGNMENT_CHAOTIC, count, 0, 10, hostile, 0, 0, objref(-1), 0);
}

void SetGuardsOnAvatar()
{
	NPCRef npc;
	int16_t i;
	uint8_t quiet;

	if (!HasRegionalGuards()) {
		/* Black Gate sets the guards it spawned on him */
		if (!SpecialMusicPlaying)
			PlayMusic(SoundNumber(MUSIC_GUARDS));
		for (i = 256; i < NPC_COUNT; i++) {
			GetNpcIbo(&npc, i);
			if (npc.valid() && CanVisit(&npc) && npc.type() == TYPE_GUARD_RED_NEUTRAL &&
				NPC(&npc)->workType == WORK_COMBAT && !IsNpcUnconscious(&npc) && !IsInMode(&npc, ATTACK_FLEE)) {
				Npc_setSchedule(&npc, WORK_COMBAT);
				CUR_SCHED(&npc).state = 1;
				Npc_setTarget(&npc, Item_getNpcNumber(&AvatarRef), 1);
			}
		}
		return;
	}
	if (!SpecialMusicPlaying)
		PlayMusic(SoundNumber(MUSIC_GUARDS));
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		quiet = 1;
		if (npc.valid() && Item_greatestDeltaToItem(npc, AvatarRef) < 31 && !IsInParty(&npc) &&
			IsRegionalGuard(i, &quiet) &&
			i != 36 && !IsInMode(&npc, ATTACK_FLEE) && !IsNpcUnconscious(&npc) && NPC(&npc)->workType != WORK_WAIT) {
			Npc_setSchedule(&npc, WORK_COMBAT);
			CUR_SCHED(&npc).state = 1;
			Npc_setTarget(&npc, Item_getNpcNumber(&AvatarRef), 1);
		}
	}
}

void DismissRegionalGuards()
{
	NPCRef npc;
	int16_t i;
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (npc.valid() && Item_greatestDeltaToItem(npc, AvatarRef) < 31 && !IsInParty(&npc) &&
			CUR_SCHED(&npc).kind == WORK_ARREST) {
			Npc_popSchedule(&npc, -1);
			Npc_setSchedule(&npc, WORK_WANDER);
		}
	}
}

extern "C" void ResetCrimeov1Globals(void)
{
	CrimeUsecodeOff = 0;
}
