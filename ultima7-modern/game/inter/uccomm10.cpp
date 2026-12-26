/* Serpent Isle SI.EXE, overlay segment 311 (file offsets 0x088310 to 0x089601, 4849 bytes).
 * Borland C++ 2.0 -mm -O -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "lowlevel.h"
#include "ucvalue.h"
#include "uclist.h"
#include "u7npc.h"
#include "item.h"
#include "voolook.h"
#include "collide.h"
#include "daze.h"
#include "actutil.h"
#include "barge.h"
#include "crime.h"
#include "makemojo.h"
#include "monsters.h"
#include "type.h"
#include "npcref.h"
#include "itemrec.h"
#include "u7ibuf.h"
#include "target.h"
#include "appts.h"
#include "movepath.h"
#include "weather.h"
#include "tools.h"

/* the flag numbers usecode tests, sets and clears */
#define ITEM_FLAG_INVISIBLE         0
#define ITEM_FLAG_ASLEEP            1
#define ITEM_FLAG_CHARMED           2
#define ITEM_FLAG_CURSED            3
#define ITEM_FLAG_DEAD              4
#define ITEM_FLAG_HURT_BY_CONTACT   5
#define ITEM_FLAG_IN_PARTY          6
#define ITEM_FLAG_PARALYZED         7
#define ITEM_FLAG_POISONED          8
#define ITEM_FLAG_PROTECTED         9
#define ITEM_FLAG_ON_MOVING_BARGE   10
#define ITEM_FLAG_OKAY_TO_TAKE      11
#define ITEM_FLAG_MIGHT             12
#define ITEM_FLAG_POWER_SAFE        13
#define ITEM_FLAG_CANT_DIE          14
#define ITEM_FLAG_IN_ACTION         15
#define ITEM_FLAG_DONT_MOVE         16
#define ITEM_FLAG_TEMPORARY         18
#define ITEM_FLAG_ACTIVE_SAILOR     20
#define ITEM_FLAG_OKAY_TO_LAND      21
#define ITEM_FLAG_IN_DUNGEON        23
#define ITEM_FLAG_SOLID             24
#define ITEM_FLAG_OINK_MODE         25
#define ITEM_FLAG_ACTIVE_BARGE      26
#define ITEM_FLAG_FREE_NPC_NUMBERS  27
#define ITEM_FLAG_MET               28
#define ITEM_FLAG_TOURNAMENT        29
#define ITEM_FLAG_ZOMBIE            30
#define ITEM_FLAG_NO_SPELL_CASTING  31
#define ITEM_FLAG_POLYMORPH         32
#define ITEM_FLAG_TATTOOED          33
#define ITEM_FLAG_READ              34
#define ITEM_FLAG_PETRA             35
#define ITEM_FLAG_FLY               36
#define ITEM_FLAG_FREEZE            37

inline void SetExtended(NPCRef &npc, uint8_t bits)
{
	npc.buffer()->typeFlagsHigh = npc.buffer()->typeFlagsHigh | bits;
}
inline void ClearExtended(NPCRef &npc, uint8_t bits)
{
	npc.buffer()->typeFlagsHigh = npc.buffer()->typeFlagsHigh & ~bits;
}
inline void SetMovement(NPCRef &npc, uint8_t bits)
{
	npc.buffer()->typeFlags = npc.buffer()->typeFlags | bits;
}
inline void ClearMovement(NPCRef &npc, uint8_t bits)
{
	npc.buffer()->typeFlags = npc.buffer()->typeFlags & ~bits;
}
inline void ChangeActivity(NPCRef &npc, int8_t activity)
{
	Npc_setSchedule(&npc, activity);
	npc.buffer()->schedules[npc.buffer()->currentSchedule].state = 1;
}
inline void SetExtended(NPCRef &&npc, uint8_t bits) { SetExtended(npc, bits); }
inline void ClearExtended(NPCRef &&npc, uint8_t bits) { ClearExtended(npc, bits); }
inline void ChangeActivity(NPCRef &&npc, int8_t activity) { ChangeActivity(npc, activity); }
inline void SetMovement(NPCRef &&npc, uint8_t bits) { SetMovement(npc, bits); }
inline void ClearMovement(NPCRef &&npc, uint8_t bits) { ClearMovement(npc, bits); }

extern int16_t ActiveSailor;
extern uint8_t PendingSteps;

int16_t GetClothingWarmth(objref npc);

/* Usecode engine calls: args - 1 is the first argument, ret takes the result. */

/* 0xa3: one of an item's flags */
void UC_GetItemFlag(Value *args, Value *ret)
{
	int16_t result = 0;
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;
	MonsterRef monster;
	uint8_t flag = ARG(args - 2, 1);

	if (!ref.valid()) {
		ret->appendInt(0);
		return;
	}
	switch (flag) {
	case ITEM_FLAG_INVISIBLE:
		result = (uint8_t)(Item_getQualityFlags(&ref) & QUALITY_INVISIBLE);
		break;
	case ITEM_FLAG_ASLEEP:
		result = NPCRef(ref).flag(NPC_ASLEEP);
		break;
	case ITEM_FLAG_CHARMED:
		result = NPCRef(ref).flag(NPC_CHARMED);
		break;
	case ITEM_FLAG_CURSED:
		result = NPCRef(ref).flag(NPC_CURSED);
		break;
	case ITEM_FLAG_DEAD:
		result = NPCRef(ref).flag(NPC_DEAD);
		break;
	case ITEM_FLAG_HURT_BY_CONTACT:
		result = NPCRef(ref).flag(NPC_HURT_BY_CONTACT);
		break;
	case ITEM_FLAG_IN_PARTY:
		result = NPCRef(ref).flag(NPC_IN_PARTY);
		break;
	case ITEM_FLAG_PARALYZED:
		result = NPCRef(ref).flag(NPC_PARALYZED);
		break;
	case ITEM_FLAG_POISONED:
		result = NPCRef(ref).flag(NPC_POISONED);
		break;
	case ITEM_FLAG_PROTECTED:
		result = NPCRef(ref).flag(NPC_PROTECTED);
		break;
	case ITEM_FLAG_ON_MOVING_BARGE:
		result = CurrentVehicle;
		break;
	case ITEM_FLAG_OKAY_TO_TAKE:
		result = Item_isOkayToTake(&ref);
		break;
	case ITEM_FLAG_POWER_SAFE:
		monster.index = GetMonsterNumber(ref);
		result = (uint8_t)monster->powerSafe;
		break;
	case ITEM_FLAG_CANT_DIE:
		monster.index = GetMonsterNumber(ref);
		result = (uint8_t)monster->deathSafe;
		break;
	case ITEM_FLAG_IN_ACTION:
		result = (uint8_t)(NPCRef(ref).buffer()->typeFlagsHigh & NPC_IN_ACTION);
		break;
	case ITEM_FLAG_DONT_MOVE:
		result = AvatarDontMove;
		break;
	case ITEM_FLAG_TEMPORARY:
		result = IsTemporary(&ref);
		break;
	case 19:
		result = (uint8_t)(Item_getQualityFlags(&ref) & 2);
		break;
	case ITEM_FLAG_ACTIVE_SAILOR:
		result = ActiveSailor;
		break;
	case ITEM_FLAG_OKAY_TO_LAND:
		result = (uint8_t)Barge_isOkayToLand(NPCRef(ref));
		break;
	case ITEM_FLAG_IN_DUNGEON:
		result = InDungeon;
		break;
	case ITEM_FLAG_SOLID:
		result = (uint8_t)ShapeInfo(ref.type())->solid;
		break;
	case ITEM_FLAG_OINK_MODE:
		result = OinkMode;
		break;
	case ITEM_FLAG_ACTIVE_BARGE:
		result = ActiveBarge;
		break;
	case ITEM_FLAG_FREE_NPC_NUMBERS:
		result = FreeNpcNumbers;
		break;
	case ITEM_FLAG_MET:
		result = NPCRef(ref).hasMetFlag();
		break;
	case ITEM_FLAG_TOURNAMENT:
		result = NPCRef(ref).hasTournamentFlag();
		break;
	case ITEM_FLAG_ZOMBIE:
		result = NPCRef(ref).hasZombieFlag();
		break;
	case ITEM_FLAG_NO_SPELL_CASTING:
		result = NPCRef(ref).hasNoCastFlag();
		break;
	case ITEM_FLAG_POLYMORPH:
		result = NPCRef(ref).hasPolymorphFlag();
		break;
	case ITEM_FLAG_TATTOOED:
		result = NPCRef(ref).hasCombatLowFlag();
		break;
	case ITEM_FLAG_READ:
		if (NPCRef(ref).isAvatar())
			result = NPCRef(ref).hasReadFlag();
		break;
	case ITEM_FLAG_PETRA:
		if (NPCRef(ref).isAvatar())
			result = NPCRef(ref).hasPetraFlag();
		break;
	case ITEM_FLAG_FLY:
		result = (uint8_t)(NPCRef(ref).buffer()->typeFlags & NPC_FLY);
		break;
	case ITEM_FLAG_FREEZE:
		if (NPCRef(ref).isAvatar())
			result = NPCRef(ref).hasFreezeFlag();
		break;
	}
	ret->appendInt(result);
}

/* 0xa4: set one of an item's flags */
void UC_SetItemFlag(Value *args, Value *)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;
	uint8_t flag = ARG(args - 2, 1);

	if (!ref.valid())
		return;
	switch (flag) {
	case ITEM_FLAG_INVISIBLE:
		Item_setInvisible(&ref);
		break;
	case ITEM_FLAG_ASLEEP:
		PutToSleep(ref);
		break;
	case ITEM_FLAG_CHARMED:
		NPCRef(ref).charm(1);
		break;
	case ITEM_FLAG_CURSED:
		ApplyCurse(ref);
		break;
	case ITEM_FLAG_DEAD:
		NPCRef(ref).changeFlags(0, NPC_DEAD);
		break;
	case ITEM_FLAG_HURT_BY_CONTACT:
		NPCRef(ref).changeFlags(0, NPC_HURT_BY_CONTACT);
		break;
	case ITEM_FLAG_PARALYZED:
		ApplyParalysis(ref);
		break;
	case ITEM_FLAG_POISONED:
		ApplyPoison(ref);
		break;
	case ITEM_FLAG_PROTECTED:
		NPCRef(ref).changeFlags(0, NPC_PROTECTED);
		break;
	case ITEM_FLAG_ON_MOVING_BARGE:
		CurrentVehicle = object;
		break;
	case ITEM_FLAG_OKAY_TO_TAKE:
		Item_setOkayToTake(&ref);
		break;
	case ITEM_FLAG_MIGHT:
		SetExtended(NPCRef(ref), NPC_MIGHT);
		break;
	case ITEM_FLAG_IN_ACTION:
		SetExtended(NPCRef(ref), NPC_IN_ACTION);
		break;
	case ITEM_FLAG_DONT_MOVE:
		if (!AvatarDontMove) {
			AvatarDontMove = 1;
			PendingSteps = 0;
			FlushPlayerInput();
			StopAutoroute(0);
		}
		break;
	case ITEM_FLAG_TEMPORARY:
		Item_setTemporary(&ref);
		break;
	case 19:
		Item_setQualityFlags(&ref, Item_getQualityFlags(&ref) | 2);
		break;
	case ITEM_FLAG_ACTIVE_SAILOR:
		ActiveSailor = object;
		break;
	case ITEM_FLAG_OINK_MODE:
		OinkMode = 1;
		break;
	case ITEM_FLAG_ACTIVE_BARGE:
		ActiveBarge = object;
		break;
	case ITEM_FLAG_MET:
		if (NPCRef(ref).isAvatar())
			break;
		NPCRef(ref).setMetFlag();
		break;
	case ITEM_FLAG_TOURNAMENT:
		NPCRef(ref).setTournamentFlag();
		break;
	case ITEM_FLAG_ZOMBIE:
		if (NPCRef(ref).isAvatar())
			break;
		NPCRef(ref).setZombieFlag();
		break;
	case ITEM_FLAG_NO_SPELL_CASTING:
		if (NPCRef(ref).isAvatar())
			break;
		NPCRef(ref).setNoCastFlag();
		break;
	case ITEM_FLAG_POLYMORPH:
		NPCRef(ref).setPolymorphFlag();
		break;
	case ITEM_FLAG_TATTOOED:
		if (!NPCRef(ref).isAvatar())
			break;
		NPCRef(ref).setCombatLowFlag();
		break;
	case ITEM_FLAG_READ:
		if (!NPCRef(ref).isAvatar())
			break;
		if (NPCRef(ref).isAvatar())
			NPCRef(ref).setReadFlag();
		break;
	case ITEM_FLAG_PETRA:
		if (NPCRef(ref).isAvatar())
			NPCRef(ref).setPetraFlag();
		break;
	case ITEM_FLAG_FLY:
		SetMovement(NPCRef(ref), NPC_FLY);
		break;
	case ITEM_FLAG_FREEZE:
		NPCRef(ref).setFreezeFlag();
		break;
	}
}

/* 0xa5: clear one of an item's flags */
void UC_ClearItemFlag(Value *args, Value *)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;
	uint8_t flag = ARG(args - 2, 1);

	if (!ref.valid())
		return;
	switch (flag) {
	case ITEM_FLAG_INVISIBLE:
		Item_setQualityFlags(&ref, Item_getQualityFlags(&ref) & ~QUALITY_INVISIBLE);
		break;
	case ITEM_FLAG_ASLEEP:
		if (NPCRef(ref).buffer()->workType == WORK_SLEEP)
			ChangeActivity(NPCRef(ref), WORK_LOITER);
		NPCRef(ref).wakeUp();
		break;
	case ITEM_FLAG_CHARMED:
		NPCRef(ref).uncharm();
		break;
	case ITEM_FLAG_CURSED:
		EndCurse(ref);
		break;
	case ITEM_FLAG_DEAD:
		NPCRef(ref).changeFlags(NPC_DEAD, 0);
		break;
	case ITEM_FLAG_HURT_BY_CONTACT:
		NPCRef(ref).changeFlags(NPC_HURT_BY_CONTACT, 0);
		break;
	case ITEM_FLAG_PARALYZED:
		EndParalysis(ref);
		break;
	case ITEM_FLAG_POISONED:
		EndPoison(ref);
		break;
	case ITEM_FLAG_PROTECTED:
		NPCRef(ref).changeFlags(NPC_PROTECTED, 0);
		break;
	case ITEM_FLAG_ON_MOVING_BARGE:
		CurrentVehicle = 0;
		break;
	case ITEM_FLAG_OKAY_TO_TAKE:
		Item_clearOkayToTake(&ref);
		break;
	case ITEM_FLAG_MIGHT:
		ClearExtended(NPCRef(ref), NPC_MIGHT);
		break;
	case ITEM_FLAG_IN_ACTION:
		ClearExtended(NPCRef(ref), NPC_IN_ACTION);
		break;
	case ITEM_FLAG_DONT_MOVE:
		if (AvatarDontMove == 2)
			UpdateNpcSchedules();
		AvatarDontMove = 0;
		FlushPlayerInput();
		break;
	case ITEM_FLAG_TEMPORARY:
		Item_clearTemporary(&ref);
		break;
	case 19:
		Item_setQualityFlags(&ref, Item_getQualityFlags(&ref) & ~2);
		break;
	case ITEM_FLAG_ACTIVE_SAILOR:
		ActiveSailor = 0;
		break;
	case ITEM_FLAG_OINK_MODE:
		OinkMode = 0;
		break;
	case ITEM_FLAG_ACTIVE_BARGE:
		ActiveBarge = 0;
		break;
	case ITEM_FLAG_MET:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearMetFlag();
		break;
	case ITEM_FLAG_TOURNAMENT:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearTournamentFlag();
		break;
	case ITEM_FLAG_ZOMBIE:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearZombieFlag();
		break;
	case ITEM_FLAG_NO_SPELL_CASTING:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearNoCastFlag();
		break;
	case ITEM_FLAG_POLYMORPH:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearPolymorphFlag();
		break;
	case ITEM_FLAG_TATTOOED:
		if (NPCRef(ref).valid())
			NPCRef(ref).clearCombatLowFlag();
		break;
	case ITEM_FLAG_READ:
		if (NPCRef(ref).isAvatar())
			NPCRef(ref).clearReadFlag();
		break;
	case ITEM_FLAG_PETRA:
		if (NPCRef(ref).isAvatar())
			NPCRef(ref).clearPetraFlag();
		break;
	case ITEM_FLAG_FLY:
		ClearMovement(NPCRef(ref), NPC_FLY);
		break;
	case ITEM_FLAG_FREEZE:
		NPCRef(ref).clearFreezeFlag();
		break;
	}
}

/* 0xb8: an NPC's body temperature */
void UC_GetTemperature(Value *args, Value *ret)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;

	if (ref.valid()) {
		uint8_t temperature = Npc_getTemperature(&ref);
		ret->appendInt(temperature);
	} else
		ret->appendInt(0);
}

/* 0xb9: how cold an NPC is, from 2 to 5; 0 for no item */
void UC_GetTemperatureZone(Value *args, Value *ret)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;

	if (!ref.valid())
		ret->appendInt(0);
	else if (Npc_packedManaLowRange(&ref))
		ret->appendInt(2);
	else if (Npc_packedManaMiddleRange(&ref))
		ret->appendInt(3);
	else if (Npc_packedManaUpperRange(&ref))
		ret->appendInt(4);
	else if (Npc_packedManaHighRange(&ref))
		ret->appendInt(5);
}

/* 0xba: set an NPC's body temperature */
void UC_SetTemperature(Value *args, Value *)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;
	uint8_t temperature = ARG(args - 2, 1);

	if (ref.valid())
		Npc_setTemperature(&ref, temperature);
}

/* 0xbb: how warmly an NPC is dressed */
void UC_GetNpcWarmth(Value *args, Value *ret)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;

	if (ref.valid()) {
		int16_t warmth = GetClothingWarmth(ref);
		ret->appendInt(warmth);
	} else
		ret->appendInt(0);
}

/* 0xbc: an NPC's identity number */
void UC_GetNPCID(Value *args, Value *ret)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;

	if (ref.valid()) {
		uint8_t id = Npc_getId(&ref);
		ret->appendInt(id);
	} else
		ret->appendInt(0);
}

/* 0xbd: set an NPC's identity number; the avatar keeps its own */
void UC_SetNPCID(Value *args, Value *)
{
	int16_t object = GetItemRef(GetListNode(args - 1, 1));
	objref ref = object;
	uint8_t id = ARG(args - 2, 1);

	if (Item_isAvatar(&ref))
		return;
	if (ref.valid())
		Npc_setId(&ref, id);
}

/* 0xa6: the avatar's skin colour */
void UC_AvatarSkin(Value *, Value *ret)
{
	ret->appendInt(Npc_getSkinColor(&AvatarRef));
}

/* 0x52: the weather */
void UC_GetWeather(Value *args, Value *ret)
{
	ret->appendInt(CurrentWeather.type);
}

/* 0x53: change the weather */
void UC_SetWeather(Value *args, Value *ret)
{
	SetWeather(&CurrentWeather, ARG(args - 1, 1));
}

/* 0x56: show one of the maps and wait for a click */
void UC_DisplayMap(Value *args, Value *ret)
{
	uint8_t map = ARG(args - 1, 1);

	ShowWorldMap(map);
	ret->appendInt(0);
}

/* Black Gate 0x48: show its one map; its usecode passes no number */
void UC_BgDisplayMap(Value *, Value *ret)
{
	ShowWorldMap(0);
	ret->appendInt(0);
}
