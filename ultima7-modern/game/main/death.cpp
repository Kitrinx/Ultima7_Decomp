/* Serpent Isle SI.EXE, overlay segment 356 (file offsets 0x0b0330 to 0x0b1b36, 6150 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

/* path: death.c */
#include "u7port.h"
#include "activity.h"
#include "death.h"
#include "lowlevel.h"
#include "iteminfo.h"
#include "u7npc.h"
#include "item.h"
#include "npcref.h"
#include "coord.h"
#include "combatai.h"
#include "init.h"
#include "actqueue.h"
#include "barge.h"
#include "bogus.h"
#include "cheat.h"
#include "itemovr1.h"
#include "makemojo.h"
#include "monsters.h"
#include "party.h"
#include "search.h"
#include "special.h"
#include "random.h"
#include "damage.h"
#include "script.h"
#include "bodies.h"
#include "cullmask.h"
#include "type.h"
#include "daze.h"
#include "palfade.h"
#include "voolook.h"
#include "ready.h"
#include "weapons.h"
#include "armor.h"
#include "collide.h"
#include "sortitem.h"
#include "voice.h"
#include "usehook.h"
#include "rules.h"
#include "typelist.h"

#define TYPE_CLASS(rec) (ShapeInfo((rec).type())->typeClass)
#define CLASS_FLAGS(rec) (ItemTypeClassFlags[TYPE_CLASS(rec)])
#define IS_NPC(rec) ((uint8_t) ((CLASS_FLAGS(rec) & CLASS_NPC) != 0))
#define NPC_FLAG(n, bit) ((uint8_t) (((n)->status & (bit)) != 0))

/* 10-byte armour records */
extern int16_t DeadPartyCount;
extern "C" objref DeadPartyMembers[];


/* a record number looked up by type; zero means none */
inline uint8_t IsNone(int16_t type)
{
	return type == 0;
}

/* type number of an item handed over by value */
inline uint16_t GetType(objref r)
{
	return r.type();
}

/* nothing stops a body of this shape standing at (x, y, z) */
#define ROOM(x, y, z, shape) (!IsTypeBlockedAt(x, y, z, shape) && !IsShapeOccluded(TypeFrame(shape), x, y, z, 0) && \
	!ShapeCrossesChunkX(TypeFrame(shape), (x) & 0xff) && !ShapeCrossesChunkY(TypeFrame(shape), (y) & 0xff))

/* Adds half of amount to an NPC's experience, at most 999999, and three training
 * points for each doubling of 100 the total passes. */
void AwardExperience(objref npc, int32_t amount)
{
	int32_t old;
	int32_t now;
	int32_t level;
	int16_t tp;

	if (IS_NPC(npc) && amount > 0) {
		old = NPC(&npc)->experience;
		now = old + (amount >> 1);
		if (now > INT32_C(999999))
			now = INT32_C(999999);
		NPC(&npc)->experience = now;
		tp = NPC(&npc)->training;
		for (level = 100; level != 0 && level <= old; level <<= 1)
			;
		for (; level != 0 && level <= now; level <<= 1)
			tp += 3;
		if (tp > 255)
			tp = 255;
		NPC(&npc)->training = tp;
	}
}

/* An NPC's fighting strength: its attributes, the traits of its monster record and
 * the weapons and armour it carries; never less than 1. */
int16_t GetCombatStrength(NPCRef who, int16_t type)
{
	int16_t t = type;
	int16_t wtype;
	int16_t atype;
	MonsterRecord m;
	AreaSearch found;
	WeaponRecord wr;
	int16_t score;
	int16_t bits;

	if (IsNone(t))
		t = MonsterLookup.get(who.type());
	MonsterRecords.read(t, &m);
	score = (uint8_t) (NPC(&who)->strength + NPC(&who)->combat) + (NPC(&who)->dexterity + 1) / 3 +
		NPC(&who)->intelligence / 5;
	score += m.sleepSafe + m.charmSafe + m.paralysisSafe + m.poisonSafe + m.intFlag + m.deathSafe + m.fly + m.swim +
		m.armor + m.damage + (m.range > 3) + (m.range > 5) + (m.powerSafe + m.startInvisible) * 8 +
		(m.ethereal + m.splits + (ScoresGazerTrait() ? m.gazerFlag : 0) + m.seeInvisible) * 2 + m.curseSafe;
	for (bits = m.immune; bits != 0; bits >>= 1)
		if (bits & 1)
			score++;
	for (bits = m.vulnerable; bits != 0; bits >>= 1)
		if (bits & 1)
			score--;
	FindItemInContainer(&found, who, FIND_EQUIPPED, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (found.found()) {
		wtype = WeaponLookup.get(found.current.type());
		if (!IsNone(wtype)) {
			WeaponRecords.read(wtype, &wr);
			score += wr.damage + wr.explodes + wr.passesBlockers + wr.autoHit * 10 +
				(wr.sleep + wr.charm + wr.paralyze + wr.noDamage) * 2 +
				(wr.curse + wr.poison + wr.drainMana + wr.drainHealth) * 2;
			switch ((uint8_t) wr.uses) {
			case 0:
				score += (wr.range > 3) + (wr.range > 5);
				break;
			case 1:
				score += NPC(&who)->combat / 5;
				break;
			case 2:
				score += NPC(&who)->combat / 3;
				break;
			case 3:
				score += wr.range / 2;
				break;
			}
		}
		atype = ArmorLookup.get(found.current.type());
		if (!IsNone(atype))
			score += ArmorRecords.get(atype)->protection;
		FindItem(&found);
	}
	if (score <= 0)
		score = 1;
	return score;
}

/* Knocks an NPC out (asleep) and returns its strength, or 0 when it cannot fall or is dead. */
int16_t KnockOut(NPCRef who, int8_t hp)
{
	int16_t type;

	type = MonsterLookup.get(who.type());
	if ((int8_t) MonsterRecords.get(type)->cantDie || NPC_FLAG(NPC(&who), NPC_DEAD))
		return 0;
	if (Item_isAvatar(&who) && PowerAvatar)
		return 0;
	if (NPC_FLAG(NPC(&who), NPC_ASLEEP) && Item_getHitPoints(&who) <= 0) {
		Item_setHitPoints(&who, hp);
		return 0;
	}
	LayDown(who, 0);
	Item_setHitPoints(&who, hp);
	NPC(&who)->changeFlags(0, NPC_ASLEEP);
	if ((uint8_t) (NPC(&who)->typeFlags & NPC_FLY)) {
		if (FallToGround(who))
			ReduceHealth(who, GenerateRandomIntegerInRange(5) + 1, DAMAGE_NORMAL, 0);
	}
	return GetCombatStrength(who, 0);
}

/* An NPC dies: a body of the matching shape takes its place nearby, its belongings go
 * into the body or to the ground, and a fallen party member joins the dead list.
 * Returns its strength. */
int16_t KillNpc(objref target, int16_t attacker, int16_t healthBefore)
{
	AreaSearch contentsSearch;
	NPCRef who = target;
	int8_t hp;
	uint8_t multipart;
	uint8_t lying;
	int16_t result;
	int16_t type;

	if (UsecodeHook(HOOK_HOOK_DIES) && who.type() == TYPE_HOOK) {
		uint8_t buf[128];

		ActionQueue.remove(who.off, 0, 0);
		/* the avatar runs Hook's function */
		buf[0] = 1;
		AppendScriptByte(buf, SCRIPT_NO_HALT);
		AppendScriptByte(buf, SCRIPT_USECODE);
		AppendScriptWord(buf, UsecodeHook(HOOK_HOOK_DIES));
		AppendScriptByte(buf, SCRIPT_FINISH);
		ActionQueue.add(1, AvatarRef.off, (char *)buf);
	}
	if (!IS_NPC(target)) {
		Item_delete(&target);
		return 0;
	}
	if (NPC_FLAG(NPC(&who), NPC_DEAD))
		return 0;
	hp = Item_getHitPoints(&who);
	AreaSearch spellSearch;
	objref body = 0;
	multipart = ShapeInfo(who.type())->multipart;
	type = MonsterLookup.get(target.type());
	/* already knocked out, and paid for then */
	if (NPC_FLAG(NPC(&who), NPC_ASLEEP) && healthBefore <= 0)
		result = 0;
	else
		result = GetCombatStrength(target, 0);
	if (multipart)
		lying = IsInSleepFrame(who);
	else
		lying = who.frame() == 13 || who.frame() == 29;
	if (FindItemInContainer(&spellSearch, who, 0, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME)) {
		while (spellSearch.found()) {
			objref spell;

			if ((int8_t) ReadyRecords.get(ReadyLookup.get(spellSearch.current.type()))->spell)
				spell = spellSearch.current;
			else
				spell = 0;
			FindItem(&spellSearch);
			if (spell.valid())
				Item_delete(&spell);
		}
	}
	NPC(&who)->changeFlags(0, NPC_DEAD);
	if ((int8_t) MonsterRecords.get(type)->noBody) {
		if (who == AvatarRef)
			AssertFail(__FILE__, 430);
		body = 0;
	} else {
		uint16_t npcnum;
		uint8_t quality;
		uint8_t quantity;
		uint16_t bodyType = GetBodyType(GetType(who));
		Coord x, y, x0, y0;
		int16_t z;

		if (Item_flipped(who))
			bodyType |= 0x8000;
		x0 = x = Item_getX(who);
		y0 = y = Item_getY(who);
		z = GetItemZAndStuff(&who).z();
		Item_detach(&who);
		if (FindBargeUnder(who).valid())
			goto place;
		if (ROOM(x, y, z, bodyType))
			goto place;
		y = Coord(Coord(y0 - GetFootprintY(Item_typeFrame(who))) + GetFootprintY(TypeFrame(bodyType)));
		if (ROOM(x, y, z, bodyType))
			goto place;
		x = Coord(Coord(x0 - GetFootprintX(Item_typeFrame(who))) + GetFootprintX(TypeFrame(bodyType)));
		if (ROOM(x, y, z, bodyType))
			goto place;
		y = y0;
		if (ROOM(x, y, z, bodyType))
			goto place;
		x = x0;
	place:
		PlaceItem(&who, x0, y0, z);
		CreateItem(&body, bodyType, x, y, z);
		npcnum = Item_getNpcNumber(&who);
		quantity = npcnum & 0x7f;
		quality = (npcnum & 0x180) >> 7;
		ItemInfo info;
		info = GetItemZAndStuff(&who);
		if ((uint8_t) (info.flags & ITEM_TEMPORARY)) {
			quality += 4;
			Item_setTemporary(&body);
		}
		Item_setQuality(&body, quality);
		Item_storeQuantity(&body, quantity);
		Item_setOkayToTake(&body);
	}
	if (!Item_isAvatar(&who)) {
		if (body.valid() && (int8_t) (CLASS_FLAGS(body) & CLASS_CONTENTS)) {
			FindItemInContainer(&contentsSearch, who, 0, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			while (contentsSearch.found()) {
				Item_setOkayToTake(&contentsSearch.current);
				FindItem(&contentsSearch);
			}
			MoveContents(&who, &objref(body.off));
		} else {
			FindItemInContainer(&contentsSearch, who, 0, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			while (contentsSearch.found()) {
				Item_setOkayToTake(&contentsSearch.current);
				FindItem(&contentsSearch);
			}
			Item_spillContents(&who);
		}
	}
	int16_t bodyFrame = GetBodyFrame(GetType(who));
	if (!lying) {
		LayDown(who, 1);
		if (who != AvatarRef && body.valid())
			ActionQueue.add(4, body, MakeScript(SCRIPT_FRAME, bodyFrame, SCRIPT_END));
	} else {
		ActionQueue.remove(who, 1, 0);
		ActionQueue.add(who, MakeScript(SCRIPT_REMOVE, SCRIPT_END));
		if (who != AvatarRef && body.valid())
			ActionQueue.add(body, MakeScript(SCRIPT_FRAME, bodyFrame, SCRIPT_END));
	}
	/* the braces are needed to reproduce the shipped code */
	if ((uint8_t) (NPC(&who)->typeFlags & NPC_FLY)) {
		FallToGround(who);
	}
	HandleNpcHit(attacker, who, hp);
	if (!(who != AvatarRef && NPC_FLAG(NPC(&who), NPC_IN_PARTY) && DeadPartyCount < 12))
		goto done;
	if (GuardianTauntsDeaths() && RollChance(4) && !IsSpeechPlaying() && !PlayerActionSuspended)
		ActionQueue.add(AvatarRef, MakeScript(SCRIPT_NO_HALT, SCRIPT_SPEECH, 22, SCRIPT_END));
	DeadPartyMembers[DeadPartyCount++] = objref(who);
	LeaveParty(&who);
done:
	return result;
}

/* Sets down beside an item what a 0x102 search of its contents turns up, where it fits. */
void RefitInventory(objref item)
{
	AreaSearch found;

	while (FindItemInContainer(&found, item, FIND_UNEQUIPPED | FIND_TOP_LEVEL_ONLY, FIND_ANY_TYPE, FIND_ANY_QUALITY,
		FIND_ANY_FRAME)) {
		Item_detach(&found.current);
		if (TryToPlaceItem(item, 0, 1)) {
			GetItemBeingDragged(&found.current);
			PlaceItem(&found.current, Item_getX(item), Item_getY(item), GetItemZAndStuff(&item).z());
		}
	}
}

/* The NPC number a body's quality and quantity stand for, or 0. */
int16_t GetBodyNpc(objref body)
{
	objref npc;
	uint8_t quality;
	uint8_t quantity;
	int16_t n;

	quality = Item_getQuality(&body);
	quantity = Item_getQuantity(&body);
	n = (quality & 3) * 0x80 + (quantity & 0x7f);
	GetNpcIbo(&npc, n);
	if (n == 1 && (body.type() != TYPE_NPC_BODY_2 || body.frame() != Npc1BodyFrame()))
		return 0;
	if (quality & 4 || !npc.valid() || n == 0 || FindBargeUnder(AvatarRef).valid())
		return 0;
	return n;
}

/* Raises the NPC a body stands for at (x, y, z) and takes it off the dead list;
 * 0 when the body stands for nobody. */
int8_t ResurrectBody(objref body, Coord x, Coord y, int16_t z)
{
	objref who;
	int16_t n;
	int16_t i = 0;

	n = GetBodyNpc(body);
	if (n == 0) {
		Item_delete(&body);
		return 0;
	}
	GetNpcIbo(&who, n);
	MoveContents(&body, &objref(who.off));
	RefitInventory(who);
	NPC(&who)->changeFlags(NPC_DEAD, 0);
	NPC(&who)->changeFlags(NPC_ASLEEP, 0);
	NPC(&who)->changeFlags(NPC_CHARMED, 0);
	NPC(&who)->changeFlags(NPC_CURSED, 0);
	NPC(&who)->changeFlags(NPC_PARALYZED, 0);
	NPC(&who)->changeFlags(NPC_POISONED, 0);
	NPC(&who)->changeFlags(NPC_PROTECTED, 0);
	Item_setQualityFlags(&who, Item_getQualityFlags(&who) & (0xff & ~QUALITY_INVISIBLE));
	Item_setHitPoints(&who, NPC(&who)->strength);
	Item_move(&who, x, y, z);
	Item_delete(&body);
	Npc_setSchedule(&who, WORK_LOITER);
	CUR_SCHED(&who).state = 1;
	ActionQueue.remove(who, 1, 0);
	ActionQueue.add(who, MakeScript(SCRIPT_LIE_FRAME, SCRIPT_KNEEL_FRAME, SCRIPT_STAND_FRAME, SCRIPT_END));
	for (i = 0; i < 12; i++) {
		if (DeadPartyMembers[i] == who) {
			for (; i < 11; i++)
				DeadPartyMembers[i] = DeadPartyMembers[i + 1];
			DeadPartyMembers[11] = 0;
			DeadPartyCount--;
			AddToParty(who, 0);
			break;
		}
	}
	return 1;
}

/* The dead list and its length. */
int16_t GetDeadPartyList(objref **list)
{
	*list = DeadPartyMembers;
	return DeadPartyCount;
}

/* Empties the dead list. */
void ClearDeadPartyList(void)
{
	DeadPartyCount = 0;
}
