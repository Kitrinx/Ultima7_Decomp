/* Serpent Isle SI.EXE, overlay segment 250 (file offsets 0x06cad0 to 0x06d630, 2912 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

/* path: vitem.c */
#include "u7port.h"
#include <new>
#include "plat.h"
#include "lowlevel.h"
#include "objref.h"
#include "itemrec.h"
#include "iteminfo.h"
#include "activity.h"
#include "coord.h"
#include "type.h"
#include "u7npc.h"
#include "init.h"
#include "flexvoo.h"
#include "debug.h"
#include "u7reload.h"
#include "uccomm5.h"
#include "easyfile.h"
#include "collide.h"
#include "search.h"
#include "mapview.h"
#include "maps.h"
#include "eggspawn.h"
#include "item.h"
#include "combmode.h"

#define TYPE_CLASS(p) (ShapeInfo((p).type())->typeClass)
#define IS_CLASS(r, c) ((int8_t) (TYPE_CLASS(r) == (c)))
#define IS_NPC(r) ((int8_t) ((ItemTypeClassFlags[TYPE_CLASS(r)] & CLASS_NPC) != 0))

/* How far a lies past b, counting forward round the map. */
inline Coord ForwardDelta(const Coord &a, const Coord &b)
{
	return Coord(a.value - b.value);
}

/* One fixed object in a chunk's U7IFIX record: cell x and y, z, type and frame. */
struct IfixEntry {
	uint8_t xy;
	uint8_t z;
	uint16_t typeFrame;
};

/* One of four cached U7IFIX region files, reused oldest first. */
struct IfixCache : VoodooFlex {
	uint8_t chunk;
	uint8_t age;
	IfixCache() { chunk = 255; age = 255; }
	void markUsed();
};

extern "C" void Egg_activate(objref, uint8_t);

char *IfixFileFormat = "u7ifix%02x";
char *IfixFilePattern = "u7ifix*.";
IfixCache IfixCaches[4];

/* Makes this the most recently used cache, ageing the ones used since. */
void IfixCache::markUsed()
{
	int16_t i;

	if (age != 0) {
		for (i = 0; i < 4; i++)
			if (IfixCaches[i].age < age)
				IfixCaches[i].age++;
		age = 0;
	}
}

/* The size of the largest U7IFIX file. */
int32_t GetLargestIfixSize(void)
{
	uint8_t done;
	int32_t max;
	plat_find ff;

	max = 0;
	done = !plat_find_first(BuildPath(StaticPath, IfixFilePattern, 0), &ff);
	while (!done) {
		if (ff.size > max)
			max = ff.size;
		done = !plat_find_next(&ff);
	}
	return max;
}

void InitIfixCaches(void)
{
	int32_t size;
	int16_t i;

	size = GetLargestIfixSize();
	for (i = 0; i < 4; i++) {
		IfixCaches[i].alloc(size);
		IfixCaches[i].age = i;
	}
}

/* The cache holding U7IFIX file n, loading it over the oldest one if none does. */
IfixCache *GetIfixCache(uint8_t n)
{
	IfixCache *cache = 0;
	int16_t i;

	for (i = 0; i < 4; i++) {
		if (IfixCaches[i].chunk == n) {
			IfixCaches[i].markUsed();
			return &IfixCaches[i];
		}
		if ((int16_t) IfixCaches[i].age == 3)
			cache = &IfixCaches[i];
	}
	if (cache == 0)
		AssertFail(__FILE__, 140);
	cache->load(BuildNumberedPath(StaticPath, IfixFileFormat, n, 0));
	cache->chunk = n;
	cache->markUsed();
	return cache;
}

/* Whether the chunk holds items UnloadChunk would delete: those made from its terrain and fixed
 * objects. */
static int8_t HasFixedItems(int16_t slot, int16_t cx, int16_t cy)
{
	objref ref;

	for (ref = ChunkItemLists[slot][cy][cx]; ref.valid(); ref = ref.next())
		if (IS_CLASS(ref, TYPE_CLASS_NONE) || IS_CLASS(ref, TYPE_CLASS_BUILDING)
			|| (uint8_t)(GetItemZAndStuff(&ref).flags & ITEM_TEMPORARY))
			return 1;
	return 0;
}

/* Brings the chunk at x, y into the world: hatches its eggs and returns hostile NPCs to combat,
 * then creates the items drawn in its terrain and its fixed objects. */
void LoadChunkItems(Coord x, Coord y, WorldView *map)
{
	int16_t cx, cy, idx, count, slot;
	uint16_t type;
	objref ref, npc;
	uint8_t region, alignment;
	IfixEntry *base;
	int16_t i;

	slot = FindRegionSlot(x, y);
	cx = (x & 0xff) >> 4;
	cy = (y & 0xff) >> 4;
	/* A saved game holds the fixed objects of the area loaded when it was saved. Reloading, only a
	 * chunk without them (past that area, as at the sides of a wider screen) gets them; no egg rolls. */
	if (ReloadingTerrain && (slot == NO_REGION || HasFixedItems(slot, cx, cy)))
		return;
	if (slot != NO_REGION && !ReloadingTerrain)
		for (ref = ChunkItemLists[slot][cy][cx]; ref.valid(); ref = ref.next()) {
			if (IS_CLASS(ref, TYPE_CLASS_EGG) && RemoteViewActive == 0) {    /* an egg */
				objref egg = ref;

				if ((int8_t)Egg_rollChance((EggRecord *) ItemAt(egg.ptr()->data.extra)))
					Egg_activate(egg, 0);
			}
			if (IS_NPC(ref)) {
				npc = ref;
				if (!IsDead(&npc) && NPC(&npc)->workType == WORK_COMBAT) {
					/* evil or chaotic */
					if ((alignment = (uint8_t) ((NPC(&npc)->status & NPC_ALIGNMENT_MASK) >> 3)) == ALIGNMENT_EVIL ||
						alignment == ALIGNMENT_CHAOTIC) {
						uint8_t oldMode = Item_getQuality(&npc);

						Npc_setSchedule(&npc, WORK_COMBAT);
						CUR_SCHED(&npc).state = 1;
						if (oldMode == ATTACK_FLEE)
							Item_setQuality(&npc, oldMode);
					}
				}
			}
		}
	/* already there when a save from a wider screen kept them */
	if (slot != NO_REGION && !ReloadingTerrain && HasFixedItems(slot, cx, cy))
		return;
	{
		int32_t addr = map->cache.getChunk(map->getChunkAt(x, y));

		for (i = 0; i < 256; i++) {
			type = TypeFrame(PeekWord(addr)).type();
			if (type >= 150 && ShapeInfo(type)->typeClass == TYPE_CLASS_NONE)
				CreateItem(&ref, TypeFrame(PeekWord(addr)), Coord(x + (i & 0xf)), Coord(y + (i >> 4)), 0);
			addr += 2;
		}
	}
	base = (IfixEntry *)FileTransferBuffer;
	region = GetRegionAt(x, y, CurrentMap);
	{
		FlexEntry entry;
		IfixEntry *fixed;
		IfixCache *cache = GetIfixCache(region);

		if (cache == 0)
			return;
		idx = cx + cy * 16;
		if (cache->getEntry(idx, &entry)) {
			count = entry.size / 4;
			cache->readRecord(idx, base, 0);
			fixed = base;
			for (i = 0; i < count; i++) {
				CreateItem(&ref, TypeFrame(fixed->typeFrame).bits, (fixed->xy >> 4) + x, (fixed->xy & 0xf) + y,
					fixed->z);
				fixed++;
			}
		}
	}
}

/* Brings in the chunks of the resident area at nx, ny that the old one at ox, oy did not hold. */
void LoadWindowChunks(Coord ox, Coord oy, Coord nx, Coord ny, WorldView *view)
{
	int16_t j;
	int16_t dx, dy;
	Coord x, y;
	int16_t i;

	y = ny;
	for (j = 0; j < 96; j += 16) {
		dy = ForwardDelta(y, oy);
		x = nx;
		for (i = 0; i < ResidentWidth + 16; i += 16) {
			if (i < ResidentWidth && j < 80) {
				dx = ForwardDelta(x, ox);
				if (RegionsChanged || dx >= ResidentWidth || dy >= 80)
					LoadChunkItems(x, y, view);
			}
			AddChunkToCollision(x, y);
			x += 16;
		}
		y += 16;
	}
	ReloadingTerrain = 0;
}

/* Deletes the container's contents that bit 3 marks, spilling nested containers first. */
void RemoveContents(objref container)
{
	objref ref;
	int8_t again;
	AreaSearch search;

	again = 0;
	FindItemInContainer(&search, container,
		FIND_INCLUDE_HIDDEN | FIND_INCLUDE_INVISIBLE | FIND_INCLUDE_CLICK_THROUGH, FIND_ANY_TYPE,
		FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (search.found()) {
		ref.off = 0;
		if ((uint8_t)(GetItemZAndStuff(&search.current).flags & ITEM_TEMPORARY))
			ref = search.current;
		FindItem(&search);
		if (ref.valid()) {
			if (GetContainedItem(&ref).valid()) {
				again = 1;
				Item_spillContents(&ref);
			}
			Item_delete(&ref);
		}
		if (!search.found() && again) {
			again = 0;
			FindItemInContainer(&search, container,
				FIND_INCLUDE_HIDDEN | FIND_INCLUDE_INVISIBLE | FIND_INCLUDE_CLICK_THROUGH, FIND_ANY_TYPE,
				FIND_ANY_QUALITY, FIND_ANY_FRAME);
		}
	}
}

/* Takes the chunk at x, y out of the world. */
void UnloadChunk(Coord x, Coord y)
{
	objref item, cur;
	int16_t slot, cy, cx;

	if (!ReloadingTerrain) {
		slot = FindRegionSlot(x, y);
		cx = (x & 0xff) >> 4;
		cy = (y & 0xff) >> 4;
		if (slot == NO_REGION)
			return;
		item = ChunkItemLists[slot][cy][cx];
		while (item.valid()) {
			cur = item;
			item = item.next();
			if (!(IS_CLASS(cur, TYPE_CLASS_NONE) || IS_CLASS(cur, TYPE_CLASS_BUILDING)
				|| (uint8_t)(GetItemZAndStuff(&cur).flags & ITEM_TEMPORARY))) {
				if (IS_CLASS(cur, TYPE_CLASS_EGG))
					Egg_clearHatched(&objref(cur.off));
				DetachItem(cur.off);
				cur.off = 0;
			}
			if (cur.valid()) {
				if (GetContainedItem(&cur).valid())
					RemoveContents(cur);
				Item_delete(&cur);
			}
		}
	}
}

/* Drops the chunks of the old resident area at ox, oy that the new one at nx, ny leaves behind. */
void UnloadWindowChunks(Coord ox, Coord oy, Coord nx, Coord ny)
{
	int16_t j;
	int16_t dx, dy;
	Coord x, y;
	int16_t i;

	y = oy;
	for (j = 0; j < 80; j += 16) {
		dy = ForwardDelta(y, ny);
		x = ox;
		for (i = 0; i < ResidentWidth; i += 16) {
			dx = ForwardDelta(x, nx);
			if (RegionsChanged || dx >= ResidentWidth || dy >= 80)
				UnloadChunk(x, y);
			x += 16;
		}
		y += 16;
	}
	ClearCollisionBuffer();
}

extern "C" void ResetVitemGlobals(void)
{
	IfixFileFormat = "u7ifix%02x";
	IfixFilePattern = "u7ifix*.";
	memset((void *)IfixCaches, 0, sizeof(IfixCaches));
}

extern "C" void ConstructVitemGlobals(void)
{
	int16_t i;

	for (i = 0; i < 4; i++)
		new (&IfixCaches[i]) IfixCache();
}
