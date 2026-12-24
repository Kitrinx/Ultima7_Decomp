/* Serpent Isle SI.EXE, resident segment 43 (file offsets 0x01d742 to 0x01dffa, 2232 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

/* path: wihh.c */
#include "u7port.h"
#include <new>
#include <stdlib.h>
#include "plat.h"
#include "objref.h"
#include "lowlevel.h"
#include "dosio.h"
#include "iteminfo.h"
#include "coord.h"
#include "u7npc.h"
#include "easyfile.h"
#include "vooalloc.h"
#include "u7manage.h"
#include "oops.h"
#include "mapview.h"
#include "bltshape.h"
#include "sounds.h"
#include "item.h"
#include "type.h"
#include "xformtbl.h"
#include "debug.h"
#include "initwp.h"
#include "equip.h"
#include "wihh.h"
#include "init.h"
#include "npcref.h"
#include "view.h"
#include "rules.h"
#include "typelist.h"

#define NUM_EQUIP_SLOTS 18
#define EQUIP_SLOT(npc, slot) (EquipList + (npc) * (NUM_EQUIP_SLOTS * 2) + (slot) * 2)

struct VoodooAddress {
	int32_t address;
	VoodooAddress(int32_t n) { address = n; }
	VoodooAddress operator+(uint16_t n) { return address + n; }
	operator int32_t() { return address; }
};

/* Where a frame's hand, or the held item's grip, sits within the frame. */
struct Hotspot {
	uint8_t x, y;
};

#define FLAG(p, m) ((uint8_t) ((NPC(p)->status & (m)) != 0))

int16_t CastingFramesLeft = 0;
/* WIHH.DAT: per type, the offset of its frames' hotspots. */
VoodooAddress WihhTable = INT32_C(0);
/* Per frame of the lit light source. */
extern const char LightSourceStrength[32] = {
	1, 1, 2, 5, 5, 5, 1, 2, 2, 2, 5, 5, 2, 1, 1, 1,
	1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};
/* The frame of a held item for each frame of the one holding it; 0 hides it. */
extern const int16_t HeldItemFrame[32] = {
	1, 1, 1, 1, 4, 3, 2, 4, 3, 2, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 2, 3, 4, 2, 3, 4, 0, 0, 0, 0, 0, 0
};
int8_t CurrentNpcTint = -1;
extern const uint8_t NpcTintColors[] = {
	0x00, 0x0e, 0x1d, 0x1e, 0x2d, 0x2e, 0x3a, 0x3b, 0x49, 0x58, 0x65, 0x66, 0x75, 0x76,
	0x85, 0x86, 0x93, 0x94, 0xa3, 0xb1, 0xb2, 0xbf, 0xc0, 0xd0, 0xd1, 0xe0, 0xdf, 0xff
};

int16_t AllocateVoodooBlock(int32_t *address, uint16_t size)
{
	if ((*address = AllocateVoodooMemory(&VoodooXmsBlock, (int32_t) size)) == 0)
		ReportOutOfVoodooMemory();
	return *address != 0;
}

ItemId GetItemInSlot(ItemId owner, uint8_t slot)
{
	ItemId result;
	objref ref;
	int16_t npc;

	result = 0;
	ref = owner;
	npc = Item_getNpcNumber(&ref);
	if (npc != -1 && slot < NUM_EQUIP_SLOTS) {
		if (slot == 20) {
			result.off = PeekWord(EQUIP_SLOT(npc, 1));
			if (!result.valid())
				result.off = PeekWord(EQUIP_SLOT(npc, 0));
		} else
			result.off = PeekWord(EQUIP_SLOT(npc, slot));
	} else if (slot == NUM_EQUIP_SLOTS)
		HaltWithMessage(__FILE__, 193, "tried to get EquipList[npc][NUM_EQUIP_SLOTS]!");
	return result;
}

/* The item in one of Black Gate's twelve slots. Its gloves cover both ring slots. Black Gate
 * read nothing for its "either hand" and "either ring" codes, 20 and 21. */
ItemId GetItemInBgSlot(ItemId owner, uint8_t slot)
{
	ItemId result;

	result = 0;
	if (slot >= BG_SLOT_COUNT)
		return result;
	result = GetItemInSlot(owner, BgSlotToSi[slot]);
	if (!result.valid() && (slot == 6 || slot == 7))
		result = GetItemInSlot(owner, 5);
	return result;
}

struct Hotspot ReadHotspot(VoodooAddress table, int16_t frame)
{
	struct Hotspot spot;
	uint16_t word;

	word = PeekWord(table.address + frame * 2);
	spot.x = word & 0xff;
	spot.y = word >> 8;
	return spot;
}

void LoadWihh(char *name)
{
	int16_t fd;
	int32_t len;

	fd = DosOpen(name);
	if (fd < 0)
		ReportFileNotFound(name);
	len = plat_file_length(fd);
	AllocateVoodooBlock(&WihhTable.address, (uint16_t) len);
	if ((int8_t) (WihhTable == 0))
		ReportOutOfVoodooMemory();
	ReadHandleToVoodoo(fd, INT32_C(0), (uint16_t) len, &WihhTable.address);
	DosClose(fd);
}

/* Each other game's WIHH.DAT. */
static uint8_t OtherWihh[MAX_GAMES][16384];

/* A word of the WIHH.DAT of a type's game, 0 past its end. */
static uint16_t ReadOtherWihhWord(uint16_t type, uint16_t offset)
{
	uint8_t *table = OtherWihh[ShapeGame(type)];

	if (offset + 1 >= (uint16_t)sizeof OtherWihh[0])
		return 0;
	return table[offset] | table[offset + 1] << 8;
}

void LoadOtherWihh(GameType game)
{
	int16_t fd = plat_game_file_open(game, "STATIC\\WIHH.DAT");
	int32_t len;

	if (fd < 0)
		ReportFileNotFound(WihhFileName);
	len = plat_file_length(fd);
	if (len > (int32_t)sizeof OtherWihh[game])
		len = sizeof OtherWihh[game];
	DosRead(fd, INT32_C(0), len, OtherWihh[game]);
	DosClose(fd);
}

/* A frame's hotspot, x and y swapped when the frame is flipped; 255 marks none. */
int8_t GetWihhHotspot(uint16_t type, int16_t frame, int8_t flip, int16_t *x, int16_t *y)
{
	Hotspot spot;
	uint16_t entry;
	*x = 255;
	*y = 255;
	/* Serpent Isle's file keeps Black Gate's entries under these numbers, which it reused */
	if (ShapeGame(type) == GAME_SI) {
		switch (type & 0x3ff) {
		case TYPE_LIGHTSOURCE:
		case TYPE_CLOTHES_BEING_MADE:
		case TYPE_MAGIC_ORBS:
		case TYPE_FLUX_ANALYZER:
		case TYPE_PLASMIC_ROD:
		case TYPE_SERPENT_ARROW:
		case TYPE_SERPENT_EARRING:
		case TYPE_PHILANDERERS_FRIEND:
			return 0;
		}
	}
	if (IsForeignShape(type))
		entry = ReadOtherWihhWord(type, (type & 0x3ff) * 2);
	else
		entry = PeekWord(WihhTable.address + type * 2);
	if (entry != 0) {
		if (IsForeignShape(type)) {
			uint16_t word = ReadOtherWihhWord(type, entry + frame * 2);

			spot.x = word & 0xff;
			spot.y = word >> 8;
		} else
			spot = ReadHotspot(WihhTable.address + entry, frame);
		if (flip) {
			*x = spot.y;
			*y = spot.x;
		} else {
			*x = spot.x;
			*y = spot.y;
		}
	}
	return *x != 255 && *y != 255;
}

/* A light source's strength, fading with its distance from the avatar. */
int16_t GetLightStrength(int16_t type, int16_t frame, ItemId obj)
{
	int16_t strength = 1;
	int16_t value, dx, dy;
	/* these lights have the same numbers in either game */
	int16_t n = type & 0x3ff;
	if (n == TYPE_LIT_LIGHTSOURCE)
		strength = LightSourceStrength[frame];
	else if (n == TYPE_FIREPIT)
		strength = frame * 2;
	else if (type == TYPE_LIGHTNING && PlayingBlackGate())
		strength = frame ? 5 : 0;
	else if (n == TYPE_AMBIENT_LIGHT)
		strength = 3;
	else if (n == TYPE_LIT_TORCH)
		strength = 5;
	else if (GlowsLikeTorch(type))
		strength = 5;
	else if (n == 526 || n == TYPE_CAMPFIRE)  /* lit lamp, campfire */
		strength = 7;
	dx = GetDelta(Item_getX(obj.off), Item_getX(AvatarRef));
	dy = GetDelta(Item_getY(obj.off), Item_getY(AvatarRef));
	value = 75 - (abs(dy) * 3 + abs(dx) * 2);
	if (value < 0)
		value = 0;
	strength *= value;
	return strength;
}

/* Draws the item in the NPC's hand at its hotspot, and adds the light of what it holds. */
void DrawHeldItem(ItemId obj, int16_t x, int16_t y)
{
	ItemSnapshot base;
	ItemRecord *source;
	ItemSnapshot *target;
	objref npc = obj.off;
	objref held;
	TypeFrame npcTypeFrame, heldTypeFrame;
	int16_t type, frame, npcFrame;
	int8_t flipped, light;
	int16_t height, npcX, npcY, heldX, heldY;
	source = npc.ptr();
	target = &base;
	target->position = source->position;
	target->typeFrame = Item_typeFrame(npc);
	npcTypeFrame = base.typeFrame;
	flipped = (npcTypeFrame.bits & 0x8000) == 0x8000;
	held.off = 0;
	if (CastingFramesLeft != 0 && npc.off == AvatarRef.off) {
		CastingFramesLeft--;
		heldTypeFrame = TYPE_CASTING_FRAMES;
	} else {
		held = objref(GetItemInSlot(npc, 1));
		heldTypeFrame = Item_typeFrame(held);
	}
	type = heldTypeFrame.type();
	frame = heldTypeFrame.frame();
	light = ShapeInfo(type)->light;
	if (GetWihhHotspot(npcTypeFrame.type(), npcTypeFrame.frame(), flipped, &npcX, &npcY)) {
		npcFrame = npcTypeFrame.frame();
		if ((type & 0x3ff) != TYPE_LIT_LIGHTSOURCE)   /* lit light source, in either game */
			frame = HeldItemFrame[npcFrame];
		if (frame != 0 && GetWihhHotspot(type, frame, flipped, &heldX, &heldY)) {
			height = Item_getZ(&npc) * 4;
			ShapeManager_draw(&gShapeManager, &Viewport, x * 8 - height - npcX + heldX + 7,
				y * 8 - height - npcY + heldY + 7, type, frame, flipped,
				(uint8_t) (Item_getQualityFlags(&npc) & QUALITY_INVISIBLE) != 0);
		}
	}
	if (held.valid()) {
		if (light && IsInOriginalLightBox(x))
			LightTotal += GetLightStrength(type, frame, held);
		PlayItemAmbientSound(type, frame, GetDelta(Item_getX(held), MainWorldView.centerX),
			GetDelta(Item_getY(held), MainWorldView.centerY));
	}
	held = objref(GetItemInSlot(npc, 0));
	heldTypeFrame = Item_typeFrame(held);
	type = heldTypeFrame.type();
	frame = heldTypeFrame.frame();
	light = ShapeInfo(type)->light;
	if (light && IsInOriginalLightBox(x))
		LightTotal += GetLightStrength(type, frame, held);
}

/* Tints the NPC about to be drawn by its state: a one-shot flash, then charmed, cursed, paralyzed,
 * protected or poisoned. */
void SetNpcTint(int16_t obj)
{
	int8_t frame = -1;
	if (obj != 0) {
		objref ref = obj;
		if ((uint8_t)(NPC(&ref)->typeFlags & NPC_HIT_FLASH)) {
			frame = 12;
			NPC(&ref)->typeFlags = NPC(&ref)->typeFlags & ~NPC_HIT_FLASH;
		} else if (FLAG(&ref, NPC_CHARMED))
			frame = 14;
		else if (FLAG(&ref, NPC_CURSED))
			frame = 15;
		else if (FLAG(&ref, NPC_PARALYZED))
			frame = 16;
		else if (FLAG(&ref, NPC_PROTECTED))
			frame = 17;
		else if (FLAG(&ref, NPC_POISONED))
			frame = 13;
	}
	if (CurrentNpcTint != frame) {
		SetXformEntries(&gShapeManager.translations, (uint8_t *)NpcTintColors, frame);
		CurrentNpcTint = frame;
	}
}

/* Gives type the hotspots WIHH.DAT holds for type source. */
void CopyWihhEntry(uint16_t type, uint16_t source)
{
	uint16_t offset;
	int16_t fd;
	fd = DosOpen(BuildPath(StaticPath, WihhFileName, 0));
	if (fd < 0)
		ReportFileNotFound(BuildPath(StaticPath, WihhFileName, 0));
	ReadFileBlock(fd, (int32_t)(source * 2), INT32_C(2), &offset);
	DosClose(fd);
	PokeWord(WihhTable.address + type * 2, offset);
}

extern "C" void ResetWihhGlobals(void)
{
	memset(OtherWihh, 0, sizeof OtherWihh);
	CastingFramesLeft = 0;
	memset(&WihhTable, 0, sizeof(WihhTable));
	CurrentNpcTint = -1;
}

extern "C" void ConstructWihhGlobals(void)
{
	new (&WihhTable) VoodooAddress(INT32_C(0));
}
