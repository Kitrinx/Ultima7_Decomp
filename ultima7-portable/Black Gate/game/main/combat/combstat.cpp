/* Black Gate U7.EXE, resident segment 13 (file offsets 0x011bd9 to 0x011f87, 942 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "u7port.h"
#include "activity.h"
#include "iteminfo.h"
#include "u7npc.h"
#include "combat.h"
#include "item.h"
#include "combmode.h"
#include "npcref.h"
#include "mapview.h"

#define ALIGNMENT(r) ((uint8_t) ((NPC(r)->status & NPC_ALIGNMENT_MASK) >> 3))

inline int8_t IsOffMap(uint8_t flags)
{
	return (int8_t)((int16_t)flags & 7) == LOCATION_OFF_MAP;
}

inline int8_t GetAttackMode(NPCRef r)
{
	return Item_getQuality(&r);
}

uint8_t IsAvatarInCombat(void)
{
	return NPC(&AvatarRef)->workType == WORK_COMBAT;
}

void Combat::unmarkNPC(uint16_t n)
{
	uint16_t word, bit;

	if (n >= NPC_COUNT)
		return;
	word = n >> 4;
	bit = n - (word << 4);
	marks[word] = marks[word] & ~(1 << bit);
}

void Combat::markNPC(uint16_t n)
{
	uint16_t word, bit;

	/* a target that is gone has no number */
	if (n >= NPC_COUNT)
		return;
	word = n >> 4;
	bit = n - (word << 4);
	marks[word] = marks[word] | (1 << bit);
}

int8_t Combat::isNPCMarked(uint16_t n)
{
	int16_t word, bit;

	if (n >= NPC_COUNT)
		return 0;
	word = n >> 4;
	bit = n - word * 16;
	if (marks[word] & (1 << bit))
		return 1;
	return 0;
}

void Combat::clearMarks()
{
	int16_t i;

	for (i = 0; i < 32; i++)
		marks[i] = 0;
}

void Combat::addMovePoints()
{
	objref npc;
	uint8_t dexterity;
	ItemInfo info;
	int16_t i;

	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (npc.valid()) {
			info = GetItemZAndStuff(&npc);
			if (!((int8_t)IsOffMap(info.flags) ? 0 : (int16_t) IsItemInCellWindow(npc)))
				continue;
			if (!(uint8_t)(Item_getQualityFlags(&npc) & QUALITY_BUSY) && !IsNpcUnconscious(&npc)) {
				dexterity = Npc_getDexterity(&npc);
				if (movePoints[i] + dexterity < 56)
					movePoints[i] += dexterity;
				else
					movePoints[i] = 56;
			}
		}
	}
}

void Combat::clearMovePoints()
{
	int16_t i;

	for (i = 0; i < NPC_COUNT; i++)
		movePoints[i] = 0;
}

int8_t Combat::isProtectee(int16_t n)
{
	objref npc;

	GetNpcIbo(&npc, n);
	if (npc.valid())
		return leaders[ALIGNMENT(&npc)] == Item_getNpcNumber(&npc);
	return 0;
}

uint8_t IsAvatarAutoAttack(void)
{
	return GetAttackMode(AvatarRef) != ATTACK_MANUAL;
}

/* evil and chaotic NPCs still in the fight */
int16_t Combat::countEnemies()
{
	objref npc;
	ItemInfo info;
	int16_t i, count;

	count = 0;
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (npc.valid()) {
			info = GetItemZAndStuff(&npc);
			if (!((int8_t)IsOffMap(info.flags) ? 0 : (int16_t) IsItemInCellWindow(npc)))
				continue;
			if (NPC(&npc)->workType == WORK_COMBAT && (ALIGNMENT(&npc) == ALIGNMENT_EVIL || ALIGNMENT(&npc) == ALIGNMENT_CHAOTIC)
				&& !IsNpcUnconscious(&npc) && !(uint8_t)(Item_getQuality(&npc) == ATTACK_FLEE))
				count++;
		}
	}
	return count;
}
