/* Serpent Isle SI.EXE, resident segment 10 (file offsets 0x00f3f3 to 0x010af0, 5885 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

/* path: collide.c */
#include "u7port.h"
#include "typefram.h"
#include "iteminfo.h"
#include "itemrec.h"
#include "objref.h"
#include "u7npc.h"
#include "vooalloc.h"
#include "collgrid.h"
#include "u7sound.h"
#include "oops.h"
#include "sounds.h"
#include "weight.h"
#include "random.h"
#include "actqueue.h"
#include "daze.h"
#include "script.h"
#include "type.h"
#include "item.h"
#include "npcref.h"
#include "coord.h"
#include "mapview.h"
#include "search.h"
#include "collide.h"
#include "colbuf.h"
#include "typelist.h"
#include "damage.h"

#define TYPE_CLASS(s) (gItemTypeInfo[(s).type()].typeClass)
#define IS_CLASS(s, n) ((uint8_t)(TYPE_CLASS(s) == (n)))
#define IS_NPC(s) ((uint8_t)((ItemTypeClassFlags[TYPE_CLASS(s)] & CLASS_NPC) != 0))
#define IS_SET(f, mask) ((int8_t)(((f) & (mask)) != 0))
#define IS_SOLID(s) ((int8_t) gItemTypeInfo[(s).type()].solid)
#define IS_CONTACT(s) ((int8_t) gItemTypeInfo[(s).type()].hazard)
#define IS_DOOR(s) ((int8_t) gItemTypeInfo[(s).type()].door)

/* the collision grid covers this many cells each way around the cell window */
#define COLLISION_CELLS 80

inline void ChangeNpcFlags(objref &npc, uint16_t clear, uint16_t set) { NPCRef(npc).changeFlags(clear, set); }

uint8_t BlockedByDoor = 0;
uint8_t InDungeon = 0;
const int32_t HeightMasks[16] = {
	INT32_C(0x0), INT32_C(0x1), INT32_C(0x5), INT32_C(0x15), INT32_C(0x55), INT32_C(0x155), INT32_C(0x555), INT32_C(0x1555),
	INT32_C(0x5555), INT32_C(0x15555), INT32_C(0x55555), INT32_C(0x155555), INT32_C(0x555555), INT32_C(0x1555555), INT32_C(0x5555555), INT32_C(0x15555555)
};

void AllocateCollisionBuffer()
{
	if ((CollisionGrid = AllocateVoodooMemory(&VoodooXmsBlock, INT32_C(0xa000))) == 0)
		ReportOutOfVoodooMemory();
}

int8_t WorldToCollisionCell(CellCoord x, CellCoord y, int16_t *dx, int16_t *dy, int16_t margin)
{
	uint16_t limit;

	*dx = x - CellWindowX;
	*dy = y - CellWindowY;
	limit = margin + COLLISION_CELLS;
	return (uint16_t)(*dx) < limit && (uint16_t)(*dy) < limit;
}

/* Borland's 32-bit left shift: from 16 up it moves the low word into the high one, by a count the 386
 * takes modulo 32. */
static int32_t ShiftLong(int32_t value, uint8_t count)
{
	if (count < 16)
		return (uint32_t)value << count;
	count = (count - 16) & 31;
	return count < 16 ? (uint32_t)value << (count + 16) : 0;
}

uint8_t IsTypeBlockedAt(CellCoord x, CellCoord y, int16_t z, TypeFrame typeFrame)
{
	int16_t dx, dy, w, h;
	int32_t mask, hits;

	BlockedByDoor = 0;
	if (WorldToCollisionCell(x, y, &dx, &dy, 0)) {
		w = GetFootprintX(typeFrame);
		h = GetFootprintY(typeFrame);
		if (w > dx || h > dy)
			return 1;
		mask = ShiftLong(HeightMasks[gItemTypeInfo[typeFrame.type()].height], z * 2);
		mask |= mask << 1;
		hits = OrCollisionBlock(dy, dx, h, w) & mask;
		if (hits & INT32_C(0xaaaaaaaa))
			BlockedByDoor = 1;
		return (hits & INT32_C(0x55555555)) != 0;
	}
	return 1;
}

uint8_t IsBoxBlockedAt(CellCoord x, CellCoord y, int16_t z, int16_t w, int16_t h, int16_t height)
{
	int16_t dx, dy;
	int32_t mask, hits;

	w--;
	h--;
	BlockedByDoor = 0;
	if (WorldToCollisionCell(x, y, &dx, &dy, 0) != 0) {
		if (w > dx || h > dy)
			return 1;
		mask = HeightMasks[height] << (z * 2);
		mask |= mask << 1;
		hits = OrCollisionBlock(dy, dx, h, w) & mask;
		if (hits & INT32_C(0xaaaaaaaa))
			BlockedByDoor = 1;
		return (hits & INT32_C(0x55555555)) != 0;
	}
	return 1;
}

uint8_t IsTypeSupportedAt(CellCoord x, CellCoord y, int16_t z, TypeFrame typeFrame)
{
	int16_t dx, dy, w, h;
	int32_t bit;

	if (WorldToCollisionCell(x, y, &dx, &dy, 0)) {
		if (z == 0)
			return 1;
		w = GetFootprintX(typeFrame);
		h = GetFootprintY(typeFrame);
		bit = ShiftLong(1, (z - 1) * 2);
		return IsCollisionBlockSet(dy, dx, h, w, bit);
	}
	return 0;
}

int16_t FindSupportLevel(CellCoord x, CellCoord y, int16_t z, TypeFrame *typeFrame)
{
	for (; z != 0; z--) {
		if (IsTypeSupportedAt(x + z, y + z, z, *typeFrame))
			break;
	}
	return z;
}

void AddTypeToCollision(CellCoord x, CellCoord y, int16_t z, TypeFrame typeFrame)
{
	int16_t dx, dy, left, w, h;
	int32_t mask;

	if (WorldToCollisionCell(x, y, &dx, &dy, 7)) {
		left = dx;
		h = GetFootprintY(typeFrame);
		if (dy >= COLLISION_CELLS) {
			h -= dy - (COLLISION_CELLS - 1);
			dy = COLLISION_CELLS - 1;
		}
		mask = HeightMasks[gItemTypeInfo[typeFrame.type()].height] << (z * 2);
		if (IS_DOOR(typeFrame))
			mask <<= 1;
		for (; dy >= 0 && h >= 0; dy--, h--) {
			dx = left;
			w = GetFootprintX(typeFrame);
			if (dx >= COLLISION_CELLS) {
				w -= dx - (COLLISION_CELLS - 1);
				dx = COLLISION_CELLS - 1;
			}
			for (; dx >= 0 && w >= 0; dx--, w--)
				OrCollisionCell(dy, dx, mask);
		}
	}
}

void AddTypeToCollision(objref item)
{
	TypeFrame typeFrame = item.ptr()->typeFrame;

	if (IS_SOLID(typeFrame))
		AddTypeToCollision(Item_getX(item), Item_getY(item), Item_getZ(&item), typeFrame);
}

void RemoveTypeFromCollision(CellCoord x, CellCoord y, int16_t z, TypeFrame typeFrame)
{
	int16_t dx, dy, left, w, h;
	int32_t mask;

	if (WorldToCollisionCell(x, y, &dx, &dy, 7)) {
		left = dx;
		h = GetFootprintY(typeFrame);
		if (dy >= COLLISION_CELLS) {
			h -= dy - (COLLISION_CELLS - 1);
			dy = COLLISION_CELLS - 1;
		}
		mask = HeightMasks[gItemTypeInfo[typeFrame.type()].height] << (z * 2);
		if (IS_DOOR(typeFrame))
			mask <<= 1;
		mask = ~mask;
		for (; dy >= 0 && h >= 0; dy--, h--) {
			dx = left;
			w = GetFootprintX(typeFrame);
			if (dx >= COLLISION_CELLS) {
				w -= dx - (COLLISION_CELLS - 1);
				dx = COLLISION_CELLS - 1;
			}
			for (; dx >= 0 && w >= 0; dx--, w--)
				AndCollisionCell(dy, dx, mask);
		}
	}
}

void RemoveTypeFromCollision(objref item)
{
	TypeFrame typeFrame = item.ptr()->typeFrame;

	if (IS_SOLID(typeFrame))
		RemoveTypeFromCollision(Item_getX(item), Item_getY(item), Item_getZ(&item), typeFrame);
}

void ClearCollisionBuffer()
{
	int16_t y, x;

	for (y = 0; y < COLLISION_CELLS; y++)
		for (x = 0; x < COLLISION_CELLS; x++)
			SetCollisionCell(y, x, INT32_C(0));
}

void AddChunkToCollision(CellCoord x, CellCoord y)
{
	AreaSearch found;

	FindItemInArea(&found, x, y, (x + 16) - 1, (y + 16) - 1,
		FIND_INCLUDE_HIDDEN | FIND_INCLUDE_INVISIBLE | FIND_INCLUDE_CLICK_THROUGH, FIND_ANY_TYPE,
		FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (found.current.valid()) {
		AddTypeToCollision(found.current);
		FindItem(&found);
	}
}

void UpdateCeiling(ItemId id)
{
	int16_t dx, dy, h, w;
	int32_t mask;
	TypeFrame typeFrame;
	objref item = id.off;
	int16_t ceiling = 15;

	if (WorldToCollisionCell(Item_getX(item), Item_getY(item), &dx, &dy, 0)) {
		typeFrame = item.ptr()->typeFrame;
		w = GetFootprintX(typeFrame);
		h = GetFootprintY(typeFrame);
		mask = 0;
		for (; dy >= 0 && h >= 0; dy--, h--)
			for (; dx >= 0 && w >= 0; dx--, w--)
				mask |= GetCollisionCell(dy, dx);
		mask &= ~HeightMasks[gItemTypeInfo[typeFrame.type()].height] << (Item_getZ(&item) * 2);
		mask &= INT32_C(0x55555555);
		while (mask != 0 && ceiling > 0) {
			ceiling--;
			mask <<= 2;
		}
	}
	CeilingZ = ceiling;
	if (CeilingZ < 15)
		UpdateDungeonState(id);
	else if (InDungeon)
		SetInDungeon(0);
}

uint8_t IsPointInItem(ItemId id, Coord x, Coord y, int16_t z)
{
	int16_t dx, dy, dz;
	objref item = id.off;
	TypeFrame typeFrame = item.ptr()->typeFrame;

	dx = Item_getX(item) - x;
	dy = Item_getY(item) - y;
	dz = z - Item_getZ(&item);
	return dx >= 0 && GetFootprintX(typeFrame) >= (uint16_t)dx
		&& dy >= 0 && GetFootprintY(typeFrame) >= (uint16_t)dy
		&& dz >= 0 && gItemTypeInfo[typeFrame.type()].height > (uint16_t)dz;
}

void SetInDungeon(uint8_t inside)
{
	if (inside != 0 && inside != InDungeon) {
		InDungeon = inside;
		PlayMusic(42);
	}
	if (!inside && InDungeon != 0) {
		InDungeon = 0;
		PlayMusic(67);
	}
}

uint8_t IsUnderMountain(ItemId id)
{
	uint8_t found = 0;

	if (id.valid()) {
		objref p, item = id.off;
		TypeFrame typeFrame;
		uint8_t chunk;
		int16_t cx, cy;
		uint16_t z;
		int16_t left, top, x, y;
		ItemInfo info;
		int16_t type;

		info = GetItemZAndStuff(&item);
		chunk = info.kind();
		if (chunk <= 3) {
			typeFrame = item.ptr()->typeFrame;
			x = item.ptr()->position.world.x;
			left = x - GetFootprintX(typeFrame);
			y = item.ptr()->position.world.y;
			top = y - GetFootprintY(typeFrame);
			cx = x >> 4;
			cy = y >> 4;
			z = (uint8_t)(Item_getZ(&item) + gItemTypeInfo[item.type()].height);
			p = ChunkItemLists[chunk][cy][cx];
			while (p.valid()) {
				typeFrame = p.ptr()->typeFrame;
				type = typeFrame.type();
				/* mountain */
				if (type == TYPE_MOUNTAIN_1 || type == TYPE_MOUNTAIN_2 || type == TYPE_MOUNTAIN_3
					|| type == TYPE_MOUNTAIN_4 || type == TYPE_MOUNTAIN_5 || type == TYPE_MOUNTAIN_6
					|| type == TYPE_SILENT_ROOF) {
					cx = p.ptr()->position.world.x;
					cy = p.ptr()->position.world.y;
					if (cx >= left && (uint16_t)(cx - GetFootprintX(typeFrame)) <= (uint16_t)x
						&& cy >= top && (uint16_t)(cy - GetFootprintY(typeFrame)) <= (uint16_t)y
						&& Item_getZ(&p) >= z) {
						found = 1;
						break;
					}
				} else if (type == TYPE_SNOW_MOUNTAIN_1 || type == TYPE_SNOW_MOUNTAIN_2
					|| type == TYPE_SNOW_MOUNTAIN_3 || type == TYPE_SNOW_MOUNTAIN_4
					|| type == TYPE_SNOW_MOUNTAIN_5 || type == TYPE_SNOW_MOUNTAIN_6) {
					cx = p.ptr()->position.world.x;
					cy = p.ptr()->position.world.y;
					if (cx >= left && (uint16_t)(cx - GetFootprintX(typeFrame)) <= (uint16_t)x
						&& cy >= top && (uint16_t)(cy - GetFootprintY(typeFrame)) <= (uint16_t)y
						&& Item_getZ(&p) >= z) {
						found = 2;
						break;
					}
				} else if (type == TYPE_ROOF_INV) {
					cx = p.ptr()->position.world.x;
					cy = p.ptr()->position.world.y;
					if (cx >= left && (uint16_t)(cx - GetFootprintX(typeFrame)) <= (uint16_t)x
						&& cy >= top && (uint16_t)(cy - GetFootprintY(typeFrame)) <= (uint16_t)y
						&& Item_getZ(&p) >= z) {
						found = 3;
						break;
					}
				}
				p = p.next();
			}
		}
	}
	return found;
}

void UpdateDungeonState(ItemId id)
{
	SetInDungeon(IsUnderMountain(id));
}

void SettleChunkItems(CellCoord x, CellCoord y)
{
	uint8_t dropped = 0;
	objref p, first;
	TypeFrame typeFrame;
	int16_t cx, cy, slot, z, w, h;

	slot = FindRegionSlot(x.value, y.value);
	if (slot == NO_REGION)
		return;
	x.value = x.value & 0xfff0;
	x.value = (x.value + WORLD_SIZE) % WORLD_SIZE;
	y.value = y.value & 0xfff0;
	y.value = (y.value + WORLD_SIZE) % WORLD_SIZE;
	AddChunkToCollision(x, y);
	cx = (x.value & 0xff) >> 4;
	cy = (y.value & 0xff) >> 4;
	p.off = first.off = ChunkItemLists[slot][cy][cx];
	while (p.valid()) {
		typeFrame = p.ptr()->typeFrame;
		if ((GetItemTypeWeight(typeFrame.type()) != 0 || IS_NPC(p.ptr()->getTypeFrame()))
			&& !(Item_getQualityFlags(&p) & QUALITY_NO_SETTLE)
			&& !IS_CLASS(p.ptr()->getTypeFrame(), TYPE_CLASS_BUILDING)
			&& (!IS_NPC(p.ptr()->getTypeFrame()) || !(GetNpcBufferForIbo(&NPCRef(p))->typeFlags & NPC_FLY))) {
			x.value = Item_getX(p);
			y.value = Item_getY(p);
			z = Item_getZ(&p);
			w = GetFootprintX(typeFrame) + 1;
			h = GetFootprintY(typeFrame) + 1;
			while (z > 0 && !IsBoxBlockedAt(x, y, z - 1, w, h, 1))
				z--;
			if (Item_getZ(&p) != (uint16_t)z) {
				Item_move(&p, x.value, y.value, z);
				if (!dropped) {
					dropped = 1;
					PlaySoundAtItem(80, p);
				}
				p = first;
				continue;
			}
		}
		p = p.next();
	}
}

void ApplyContactEffect(objref npc, objref item)
{
	uint8_t both = 0;
	uint16_t type = item.type();
	uint8_t hit;

	if (!(Item_getQualityFlags(&item) & QUALITY_BUSY)) {
		hit = 0;
		switch (type) {
		case TYPE_CAMPFIRE:
			if (item.frame() == 8)
				break;
			ActionQueue.add(npc.off, MakeScript(SCRIPT_NO_HALT, SCRIPT_HIT, GenerateRandomIntegerInRange(2) + 2,
				DAMAGE_FIRE, SCRIPT_END));
			hit = 1;
			break;
		case TYPE_BLUE_FLAME:
		case TYPE_FIRE_FIELD:
			ActionQueue.add(npc.off, MakeScript(SCRIPT_NO_HALT, SCRIPT_HIT, GenerateRandomIntegerInRange(2) + 2,
				DAMAGE_FIRE, SCRIPT_END));
			hit = 1;
			break;
		case TYPE_FIELD_POISON:
			if (item.frame() >= 4 && ApplyPoison(npc)) {
				both = 1;
				hit = 1;
			}
			break;
		case TYPE_FIELD_SLEEP:
			if (item.frame() >= 6 && PutToSleep(npc)) {
				PutToSleep(npc);
				both = 1;
				hit = 1;
			}
			break;
		case TYPE_CALTROPS:
			ActionQueue.add(npc.off, MakeScript(SCRIPT_NO_HALT, SCRIPT_HIT, GenerateRandomIntegerInRange(1) + 1,
				DAMAGE_NORMAL, SCRIPT_END));
			hit = 1;
			break;
		}
		if (hit)
			ChangeNpcFlags(npc, 0, NPC_HURT_BY_CONTACT);
		if (both)
			ActionQueue.add(item.off, MakeScript(SCRIPT_REMOVE, SCRIPT_PREV_FRAME_MIN, SCRIPT_CONTINUE,
				SCRIPT_PREV_FRAME_MIN, SCRIPT_LOOP, -3, item.frame(), SCRIPT_END));
	}
}

void CheckContactEffects(objref npc)
{
	Coord cx, cy, left, top, x, y, px, py;
	int16_t i, j, cxi, cyi, z, topZ;
	objref p;
	TypeFrame typeFrame, other;
	uint8_t chunk;
	int16_t itemZ;

	ChangeNpcFlags(npc, NPC_HURT_BY_CONTACT, 0);
	x = Item_getX(npc);
	y = Item_getY(npc);
	z = Item_getZ(&npc);
	typeFrame = npc.ptr()->typeFrame;
	left = x - GetFootprintX(typeFrame);
	top = y - GetFootprintY(typeFrame);
	topZ = gItemTypeInfo[typeFrame.type()].height + z - 1;
	for (i = 0; i < 2; i++) {
		for (j = 0; j < 2; j++) {
			cx = x + i * 16;
			cy = y + i * 16;    /* i, not j, as shipped */
			chunk = FindRegionSlot(cx, cy);
			if (chunk != NO_REGION) {
				cxi = (cx & 0xff) >> 4;
				cyi = (cy & 0xff) >> 4;
				for (p = ChunkItemLists[chunk][cyi][cxi]; p.valid(); p = p.next()) {
					if (IS_CONTACT(p.ptr()->getTypeFrame())) {
						px = Item_getX(p);
						py = Item_getY(p);
						itemZ = Item_getZ(&p);
						other = p.ptr()->typeFrame;
						if (px >= left && px - GetFootprintX(other) <= x
							&& py >= top && py - GetFootprintY(other) <= y
							&& (uint16_t)(gItemTypeInfo[other.type()].height + itemZ - 1) >= (uint16_t)z
							&& itemZ <= topZ) {
							ApplyContactEffect(npc, p);
							break;
						}
					}
				}
			}
			if (IS_SET(GetNpcBufferForIbo(&NPCRef(npc))->status, NPC_HURT_BY_CONTACT))
				break;
		}
		if (IS_SET(GetNpcBufferForIbo(&NPCRef(npc))->status, NPC_HURT_BY_CONTACT))
			return;
	}
}

extern "C" void ResetCollideGlobals(void)
{
	BlockedByDoor = 0;
	InDungeon = 0;
}
