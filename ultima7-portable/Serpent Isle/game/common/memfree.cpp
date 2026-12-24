/* Serpent Isle SI.EXE, resident segment 62 (file offsets 0x02aa6f to 0x02ab10, 161 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder chosen by subsystem.
 */

#include "u7port.h"
#include "vooalloc.h"
#include "memapi.h"
#include "memfree.h"
#include "action.h"
#include "actqueue.h"
#include "gumpmgr.h"
#include "movepath.h"
#include "spellbk.h"
#include <new>

/* DOS opened no window and ran no usecode when its near heap ran low. That heap is the host's now, so
 * this works out what DOS had left: its free bytes in quiet play, less the blocks play adds. */
#define NEAR_FREE 16086

uint16_t StartupNearFree = 0;
NearMemoryInfo NearMemory;

NearMemoryInfo::NearMemoryInfo()
{
	StartupNearFree = NEAR_FREE;
}

/* What a block of size bytes took from Borland's heap. */
static uint16_t NearBlock(uint16_t size)
{
	return size < 3 ? 8 : (size + 5) & ~1;
}

static uint16_t CountLinks(DoubleLink *link)
{
	uint16_t count = 0;

	for (; link; link = link->next)
		count++;
	return count;
}

static uint16_t CountControls(Control *control)
{
	uint16_t count = 0;

	for (DoubleLink *link = control->children.head; link; link = link->next)
		count += 1 + CountControls(((ControlNode *) link)->child);
	for (DoubleLink *link = control->children.savedHead; link; link = link->next)
		count += 1 + CountControls(((ControlNode *) link)->child);
	return count;
}

/* A window without its controls, at its DOS size. */
static uint16_t MeasureGump(Gump *gump)
{
	if (dynamic_cast<InventoryGump *>(gump))
		return NearBlock(865);
	if (dynamic_cast<StatsGump *>(gump))
		return NearBlock(320);
	if (dynamic_cast<CombatStatsGump *>(gump))
		return NearBlock(563);
	if (dynamic_cast<Spellbook *>(gump))
		return NearBlock(177) + 8 * NearBlock(24);      /* and its spells */
	if (dynamic_cast<SpellScrollGump *>(gump))
		return NearBlock(114);
	if (JawboneGump *jawbone = dynamic_cast<JawboneGump *>(gump))
		return NearBlock(555) + CountLinks(jawbone->contents.items.head) * NearBlock(11);
	return NearBlock(113) + CountLinks(((ContainerGump *) gump)->contents.items.head) * NearBlock(11);
}

uint16_t NearMemoryInfo::getNearFree()
{
	uint16_t used = WorldArea ? NearBlock(26) : 0;
	int16_t i;

	for (DoubleLink *link = OpenItemDialogsList.head; link; link = link->next) {
		Gump *gump = ((GumpNode *) link)->dialog;

		used += NearBlock(8) + MeasureGump(gump) + CountControls(gump) * NearBlock(8);
	}
	for (i = 0; i < 10; i++)
		if (BarkTexts[i])
			used += NearBlock(30) + (BarkTexts[i]->message.len > 0 ? NearBlock(BarkTexts[i]->message.len + 1) : 0);
	for (i = 0; ActionQueue.entries && i < ACTION_SLOTS; i++)
		if (ActionQueue.entries[i].script && ActionQueue.entries[i].script != EmptyScript)
			used += NearBlock(ActionQueue.entries[i].script[0]);
	for (i = 0; i < 15; i++)
		if (NPCRoutes[i])
			used += NearBlock(38);
	if (Autoroute)
		used += NearBlock(38);
	return StartupNearFree - used;
}

extern "C" void GetMemoryInfo(struct MemInfo *m)
{
	m->nearFree = NearMemory.getNearFree();
	m->farFree = GetFarHeapFree(0);
	m->highFree = VoodooXmsBlock.free;
}

extern "C" void ResetMemfreeGlobals(void)
{
	StartupNearFree = 0;
}

extern "C" void ConstructMemfreeGlobals(void)
{
	new (&NearMemory) NearMemoryInfo();
}
