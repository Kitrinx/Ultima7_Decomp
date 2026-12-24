/* Serpent Isle SI.EXE, overlay segment 353 (file offsets 0x0ad080 to 0x0ad2c6, 582 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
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

#define KIND(b) ((int8_t) ((int16_t) (b) & 7))
#define IS_KIND(b, k) ((int8_t) (KIND(b) == (k)))
#define FLAG(v, m) ((uint8_t) ((v) & (m)))
#define ALIGNMENT(r) ((uint8_t) ((NPC(r)->status & NPC_ALIGNMENT_MASK) >> 3))
#define IS_ATTACK_MODE(r, m) ((uint8_t) (Item_getQuality(r) == (m)))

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

void Combat::clearMovePoints()
{
	int16_t i;

	for (i = 0; i < NPC_COUNT; i++)
		movePoints[i] = 0;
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
			if (!(IS_KIND(info.flags, LOCATION_OFF_MAP) ? 0 : (int16_t) IsItemInCellWindow(npc)))
				continue;
			if (NPC(&npc)->workType == WORK_COMBAT && (ALIGNMENT(&npc) == ALIGNMENT_EVIL || ALIGNMENT(&npc) == ALIGNMENT_CHAOTIC)
				&& !IsNpcUnconscious(&npc) && !IS_ATTACK_MODE(&npc, ATTACK_FLEE))
				count++;
		}
	}
	return count;
}
