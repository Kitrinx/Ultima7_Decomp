/* Black Gate U7.EXE, resident segment 13 (file offsets 0x011bd9 to 0x011f87, 942 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "activity.h"
#include "iteminfo.h"
#include "u7npc.h"
#include "combat.h"
#include "item.h"
#include "combmode.h"
#include "npcref.h"
#include "mapview.h"

#define ALIGNMENT(r) ((unsigned char) ((NPC(r)->status & NPC_ALIGNMENT_MASK) >> 3))

inline char IsOffMap(unsigned char flags)
{
	return (char)((int)flags & 7) == LOCATION_OFF_MAP;
}

inline char GetAttackMode(NPCRef r)
{
	return Item_getQuality(&r);
}

unsigned char IsAvatarInCombat(void)
{
	return NPC(&AvatarRef)->workType == WORK_COMBAT;
}

void Combat::unmarkNPC(unsigned n)
{
	unsigned word, bit;

	word = n >> 4;
	bit = n - (word << 4);
	marks[word] = marks[word] & ~(1 << bit);
}

void Combat::markNPC(unsigned n)
{
	unsigned word, bit;

	word = n >> 4;
	bit = n - (word << 4);
	marks[word] = marks[word] | (1 << bit);
}

char Combat::isNPCMarked(unsigned n)
{
	int word, bit;

	word = n >> 4;
	bit = n - word * 16;
	if (marks[word] & (1 << bit))
		return 1;
	return 0;
}

void Combat::clearMarks()
{
	int i;

	for (i = 0; i < 32; i++)
		marks[i] = 0;
}

void Combat::addMovePoints()
{
	objref npc;
	unsigned char dexterity;
	ItemInfo info;
	int i;

	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (npc.valid()) {
			info = GetItemZAndStuff(&npc);
			if (!((char)IsOffMap(info.flags) ? 0 : (int) IsItemInCellWindow(npc)))
				continue;
			if (!(unsigned char)(Item_getQualityFlags(&npc) & QUALITY_BUSY) && !IsNpcUnconscious(&npc)) {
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
	int i;

	for (i = 0; i < NPC_COUNT; i++)
		movePoints[i] = 0;
}

char Combat::isProtectee(int n)
{
	objref npc;

	GetNpcIbo(&npc, n);
	if (npc.valid())
		return leaders[ALIGNMENT(&npc)] == Item_getNpcNumber(&npc);
	return 0;
}

unsigned char IsAvatarAutoAttack(void)
{
	return GetAttackMode(AvatarRef) != ATTACK_MANUAL;
}

/* evil and chaotic NPCs still in the fight */
int Combat::countEnemies()
{
	objref npc;
	ItemInfo info;
	int i, count;

	count = 0;
	for (i = 0; i < NPC_COUNT; i++) {
		GetNpcIbo(&npc, i);
		if (npc.valid()) {
			info = GetItemZAndStuff(&npc);
			if (!((char)IsOffMap(info.flags) ? 0 : (int) IsItemInCellWindow(npc)))
				continue;
			if (NPC(&npc)->workType == WORK_COMBAT && (ALIGNMENT(&npc) == ALIGNMENT_EVIL || ALIGNMENT(&npc) == ALIGNMENT_CHAOTIC)
				&& !IsNpcUnconscious(&npc) && !(unsigned char)(Item_getQuality(&npc) == ATTACK_FLEE))
				count++;
		}
	}
	return count;
}
