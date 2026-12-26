/* Black Gate U7.EXE, resident segment 62 (file offsets 0x024fdf to 0x025c98, 3257 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include <dos.h>
#include "lowlevel.h"
#include "activity.h"
#include "dosio.h"
#include "item.h"
#include "voolook.h"
#include "easyfile.h"
#include "u7manage.h"
#include "datanode.h"
#include "sche.h"
#include "appts.h"
#include "itembuf.h"
#include "makemojo.h"
#include "monsters.h"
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
#include "typelist.h"

#define NPC_FLAG(r, mask) ((unsigned char)((NPC(r)->status & (mask)) != 0))
#define VISIBLE(r) ((char)(GetItemKind(r) == LOCATION_OFF_MAP) ? 0 : IsItemInCellWindow((r)->off))

/* IsInCombat on a copy of the reference. */
inline unsigned char IsFighting(NPCRef r)
{
	NPCRef *p = &r;
	return NPC(p)->workType == WORK_COMBAT && IsOnOutermostSchedule(p);
}

/* The U7NBUF.DAT file in a saved game: every NPC buffer and equip list. */

char *U7NBufFileName = "U7NBUF.DAT";
NpcSaver NpcBufferFile;

char *NpcSaver::name()
{
	return U7NBufFileName;
}

void NpcSaver::save(char *dir)
{
	int file;
	int i;

	file = CreateFileOrFail(BuildPath(dir, U7NBufFileName, 0));
	for (i = 0; i < NpcRecordCount + ExtraNpcRecordCount; i++) {
		GetCachedNpcBuffer(&NpcPool, i)->ref = NpcItemRefs[i];
		DosWrite(file, -1L, (long)sizeof(NpcBuffer), GetCachedNpcBuffer(&NpcPool, i));
	}
	DosWrite(file, -1L, 2L, &FreeNpcNumbers);
	DosWrite(file, -1L, 2L, &FreeMonsterNumbers);
	WriteHandleFromVoodoo(file, -1L, (unsigned) ((NpcRecordCount + ExtraNpcRecordCount) * 24), EquipList);
	DosClose(file);
}

void NpcSaver::refresh(char *directory)
{
	ResetNpcSchedules();
	save(directory);
}

void NpcSaver::load(char *directory)
{
	int file;
	int i;
	file = OpenFileOrFail(BuildPath(directory, U7NBufFileName, 0));
	for (i = 0; i < NpcRecordCount + ExtraNpcRecordCount; i++) {
		DosRead(file, -1L, (long)sizeof(NpcBuffer), GetCachedNpcBuffer(&NpcPool, i));
		NpcItemRefs[i] = GetCachedNpcBuffer(&NpcPool, i)->ref;
	}
	DosRead(file, -1L, 2L, &FreeNpcNumbers);
	DosRead(file, -1L, 2L, &FreeMonsterNumbers);
	ReadHandleToVoodoo(file, -1L, (unsigned)((NpcRecordCount + ExtraNpcRecordCount) * 24), &EquipList.address);
	DosClose(file);
}

unsigned char FindAvatarNpc(void)
{
	unsigned char found;
	objref handle;
	int i;

	found = 0;
	for (i = 0; i < NpcRecordCount; i++) {
		GetNpcIbo(&handle, i);
		if (handle.valid()) {
			if (handle.type() == TYPE_M_AVATAR || handle.type() == TYPE_F_AVATAR) {
				AvatarRef = handle;
				found = 1;
				if (!Npc_isMale(&AvatarRef)) {
					RemapShapeRecord(TYPE_M_AVATAR, TYPE_F_AVATAR);
					CopyWihhEntry(TYPE_M_AVATAR, TYPE_F_AVATAR);
				} else {
					RemapShapeRecord(TYPE_M_AVATAR, TYPE_M_AVATAR);
					CopyWihhEntry(TYPE_M_AVATAR, TYPE_M_AVATAR);
				}
				break;
			}
		}
	}
	return found;
}

void Npc_clearTargets(objref *who)
{
	GetNpcBufferForIbo(who)->primaryTarget = -1;
	GetNpcBufferForIbo(who)->secondaryTarget = -1;
	GetNpcBufferForIbo(who)->oppressor = -1;
}

/* Starts a new work type: resets the schedule stack, picks the attack mode (party members keep
 * theirs), and on entering combat readies a weapon, may bark a battle cry and starts battle music. */
void Npc_setSchedule(objref *who, char activity)
{
	int i, type, grade;
	int unusedWeapon = GetNpcWeapon(&NPCRef(*who));
	objref other;
	unsigned char bark;

	if (Item_isAvatar(who)) {
		if (activity == WORK_FOLLOW_AVT)
			ResetPartyFormation();
		AvatarInCombat = activity == WORK_COMBAT;
		if (NPC(who)->workType == WORK_COMBAT && activity == WORK_FOLLOW_AVT && CombatGroups.countEnemies())
			PlayMusic(16);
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
	if (NPC_FLAG(who, NPC_IN_PARTY) || (unsigned char)(NPC(who)->typeFlagsHigh & NPC_CONJURED)) {
		Item_setQuality(who, NPC(who)->defaultAttackMode);
	} else {
		grade = 0;
		type = MonsterLookup.get(who->type());
		for (; grade < 3; grade++) {
			if (!GenerateRandomIntegerInRange(
				BehaviorAttackOdds[(unsigned char)(MonsterRecords.get(type)->behavior - 1)][grade]))
				break;
		}
		Item_setQuality(who,
			BehaviorAttackModes[(unsigned char)(MonsterRecords.get(type)->behavior - 1)][grade]);
		NPC(who)->defaultAttackMode =
			BehaviorAttackModes[(unsigned char)(MonsterRecords.get(type)->behavior - 1)][grade];
	}
	Npc_clearTargets(who);
	if (activity == WORK_COMBAT) {
		NPC(who)->typeFlagsHigh = NPC(who)->typeFlagsHigh & ~NPC_BLEEDING;
		NPC(who)->face = 0;
		SelectWeapon(*who, 0, 0);
		if (!Item_isAvatar(who) && RollChance(3)) {
			if (NPC_FLAG(who, NPC_IN_PARTY) || (unsigned char)(NPC(who)->typeFlagsHigh & NPC_CONJURED)) {
				bark = 0;
				for (i = 0; i < NPC_COUNT; i++) {
					GetNpcIbo(&other, i);
					if (other.valid() && VISIBLE(&other) &&
						!NPC_FLAG(&other, NPC_IN_PARTY) &&
						!(unsigned char)(NPC(&other)->typeFlagsHigh & NPC_CONJURED) &&
						NPC(&other)->workType == WORK_COMBAT) {
						bark = 1;
						break;
					}
				}
			} else
				bark = 1;
			if (bark)
				SpriteManager_barkOnItem(&gSpriteManager, who->off,
					GetGameText(1, GenerateRandomIntegerInRange(3) + 57), 3, 15, 0);
		}
		ActionQueue.remove(who->off, 1, 0);
		if (NPC(who)->workType == WORK_THIEF)
			NPC(who)->setAlignment(ALIGNMENT_EVIL);
		if (!NPC_FLAG(who, NPC_DEAD) && VISIBLE(who) &&
			(GetAlignment(who) == ALIGNMENT_CHAOTIC || GetAlignment(who) == ALIGNMENT_EVIL)) {
			if (!SpecialMusicPlaying)
				PlayMusic(10);
			CombatGroups.battleMusic = 1;
		}
	}
	StopPaths(*who);
	NPC(who)->workType = activity;
}

void Npc_runSchedule(objref *who)
{
	objref ref;

	if (CUR_SCHED(who).kind <= 0)
		return;
	if (CUR_SCHED(who).kind >= 53)
		return;
	if (WorkTypeHandlers[CUR_SCHED(who).kind] != 0) {
		ref = objref(who->off);
		(*WorkTypeHandlers[CUR_SCHED(who).kind])(&ref);
	}
}

void Npc_pushSchedule(objref *who, char activity, int x, int y)
{
	if (NPC(who)->currentSchedule < 5) {
		NPC(who)->currentSchedule++;
		CUR_SCHED(who).kind = activity;
		CUR_SCHED(who).state = 0;
		CUR_SCHED(who).x = x;
		CUR_SCHED(who).y = y;
	}
}

void Npc_popSchedule(objref *who, int result)
{
	NPC(who)->result = result;
	if (NPC(who)->currentSchedule > 0) {
		NPC(who)->currentSchedule--;
		if (!IsFighting(*who))
			CUR_SCHED(who).state++;
	}
}
