/* Serpent Isle SI.EXE, resident segment 78 (file offsets 0x030d53 to 0x03199f, 3148 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Z rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "lowlevel.h"
#include "dosio.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "cast.h"
#include "oops.h"
#include "type.h"
#include "npcref.h"
#include "equip.h"
#include "voonpc.h"
#include "rules.h"
#include "typelist.h"

/* Saved records omit the live next link. */
#define ITEM_DATA(off) ItemAt((off) + sizeof(int16_t))
#define CONTENTS(off) ((Contents *)ItemAt(off))
#define TYPE_CLASS(rec) (ShapeInfo((rec).type())->typeClass)
#define CLASS_FLAGS(rec) (ItemTypeClassFlags[TYPE_CLASS(rec)])

#define MAX_STACK 100
/* 2 or 3: the next item comes from game marker - 2 */
#define GAME_MARKER 2

struct Contents {
	int16_t first;
};

inline uint8_t IsInContainer(objref *r)
{
	ItemInfo info = GetItemZAndStuff(r);

	return info.kind() >= LOCATION_CONTAINED;
}

char *MlmFileName = "mlm.txt";
static int16_t FixSavedShape = 0;

/* Moves all of source's contents into dest when dest holds nothing; an NPC source loses its
 * equipment slots too. */
int8_t MoveContents(objref *source, objref *dest)
{
	int16_t from, to;
	objref current;
	int16_t npc, i;

	if (source->isContainer() && dest->isContainer()) {
		from = source->ptr()->data.extra;
		to = dest->ptr()->data.extra;
		if (source->isNpc()) {
			objref actor;
			actor = objref(source->off);
			npc = Item_getNpcNumber(&actor);
			if (npc != -1) {
				for (i = 0; i < 18; i++) {
					PokeWord(EquipList + npc * 36 + i * 2, 0);
				}
			}
			Item_clearWeaponReady(*source);
		}
		if (CONTENTS(to)->first == 0) {
			current.off = CONTENTS(from)->first;
			CONTENTS(to)->first = current.off;
			CONTENTS(from)->first = 0;
			while (current.valid()) {
				Item_setContainer(&current, dest->off);
				Item_setLocationKind(&current, LOCATION_CONTAINED);
				current = current.next();
			}
			return 1;
		}
	}
	return 0;
}

uint8_t CloneItem(objref *source)
{
	objref copy;
	uint16_t saved;
	int16_t npc;

	if (source->isNpc()) {
		if (!CreateNpc(&copy, Item_typeFrame(*source), 0, 0, 0))
			return 0;
		npc = Item_getNpcNumber(&copy);
		saved = GetCachedNpcBuffer(&NpcPool, npc)->nextFree;
		/* The Pascal call fetched the clone's slot before the source lookup could evict it. */
		struct NpcBuffer *destination = GetCachedNpcBuffer(&NpcPool, npc);
		MoveFarMemory(destination, GetCachedNpcBuffer(&NpcPool, NPCRef(*source).number()), sizeof(struct NpcBuffer));
		GetCachedNpcBuffer(&NpcPool, npc)->nextFree = saved;
		/* the copy takes the source's flags too */
		PackNpcStats(GetCachedNpcBuffer(&NpcPool, npc), NPCRef(*source).number());
		UnpackNpcStats(GetCachedNpcBuffer(&NpcPool, npc), npc);
		NpcItemRefs[npc] = copy.off;
		if (!Item_detach(&copy)) {
			copy.off = 0;
		}
	} else {
		CreateItem(&copy, Item_typeFrame(*source));
	}
	if (copy.valid()) {
		Item_setGameType(copy, Item_gameType(*source));
		SetItemZAndStuff(&copy, GetItemZAndStuff(source));
		Item_setHitPoints(&copy, Item_getHitPoints(source));
		Item_storeQuantity(&copy, Item_getQuantity(source));
		Item_setQuality(&copy, Item_getQuality(source));
		Item_setQualityFlags(&copy, Item_getQualityFlags(source));
		Item_setQualityFlags(&copy, Item_getQualityFlags(&copy) & ~QUALITY_BUSY);
		if (Item_isOkayToTake(source)) {
			Item_setOkayToTake(&copy);
		}
		return 1;
	}
	return 0;
}

/* Whether second can join first's stack: the same quantity type and frame (unless the frame shows
 * the quantity), and at most MAX_STACK together. */
uint8_t CanStackWith(objref *first, objref second)
{
	int16_t type = first->type();
	int16_t quantity;

	if (ShapeInfo(type)->typeClass == TYPE_CLASS_QUANTITY && second.type() == (uint16_t)type &&
		(HasQuantityFrames(type) || first->frame() == second.frame())) {
		quantity = Item_getQuantity(first) + Item_getQuantity(&second);
		if (quantity <= MAX_STACK) {
			return 1;
		}
	}
	return 0;
}

uint8_t PlaceDraggedInContainer(objref *object, objref container)
{
	object->off = DetachedItems.off;
	if (object->valid() && container.valid()) {
		DetachedItems.off = object->ptr()->next;
		objref last = GetContainedItem(&container);
		if (!last.valid()) {
			Item_linkIntoContainer(object, container);
		} else {
			Item_setLocationKind(object, LOCATION_CONTAINED);
			Item_setContainer(object, container);
			while (last.next().valid()) {
				last = last.next();
			}
			last.ptr()->next = object->off;
			object->ptr()->next = 0;
		}
		return 1;
	}
	return 0;
}

/* A length byte, then the item's records less the first one's next link: 6, 12 or 18 bytes.
 * Another game's item has a byte before them: GAME_MARKER plus its game. */
void WriteItemRecord(objref *object, int16_t file)
{
	uint8_t length;
	int16_t extra;

	if (Item_gameType(*object) != PlayedGame()) {
		length = GAME_MARKER + Item_gameType(*object);
		DosWrite(file, -INT32_C(1), INT32_C(1), &length);
	}
	switch (CLASS_FLAGS(*object) & CLASS_RECORDS) {
	case 0:
		length = 6;
		DosWrite(file, -INT32_C(1), INT32_C(1), &length);
		DosWrite(file, -INT32_C(1), INT32_C(6), ITEM_DATA(object->off));
		break;
	case 1:
	case 2:
		length = 12;
		DosWrite(file, -INT32_C(1), INT32_C(1), &length);
		DosWrite(file, -INT32_C(1), INT32_C(4), ITEM_DATA(object->off));
		extra = object->ptr()->data.extra;
		DosWrite(file, -INT32_C(1), INT32_C(8), ITEM(extra));
		break;
	case 3:
		length = 18;
		DosWrite(file, -INT32_C(1), INT32_C(1), &length);
		DosWrite(file, -INT32_C(1), INT32_C(4), ITEM_DATA(object->off));
		extra = object->ptr()->data.extra;
		DosWrite(file, -INT32_C(1), INT32_C(6), ITEM(extra));
		extra = ITEM(extra)->data.extra;
		DosWrite(file, -INT32_C(1), INT32_C(8), ITEM(extra));
		break;
	}
}

/* Writes the list from object on, contents depth first, NPCs and type class 0 skipped. A 1 closes a
 * container's contents and a 0 ends the list. */
void WriteItemTree(objref *object, int16_t file)
{
	uint8_t marker, contained;
	objref child, parent, root;

	if (IsInContainer(object)) {
		root = Item_getContainer(object);
	} else {
		root.off = 0;
	}
	while (object->valid()) {
		if (object->isNpc() || (int8_t)(TYPE_CLASS(*object) == TYPE_CLASS_NONE)) {
			object->off = object->ptr()->next;
		} else {
			WriteItemRecord(object, file);
			child = GetContainedItem(object);
			if (child.valid()) {
				*object = child;
			} else {
				contained = IsInContainer(object);
				parent = Item_getContainer(object);
				for (object->off = object->ptr()->next;
					!object->valid();
					object->off = object->ptr()->next) {
					if (contained && parent != root) {
						marker = 1;
						DosWrite(file, -INT32_C(1), INT32_C(1), &marker);
						*object = parent;
						contained = IsInContainer(object);
						parent = Item_getContainer(object);
					} else {
						break;
					}
				}
			}
		}
	}
	marker = 0;
	DosWrite(file, -INT32_C(1), INT32_C(1), &marker);
}

void ReadItemRecord(objref *object, int16_t file, int16_t length, objref link, int16_t mode, GameType game)
{
	int16_t extra;
	uint8_t data[18];

	DosRead(file, -INT32_C(1), length, data);
	if (FixSavedShape && game == PlayedGame() && data[2] == 207 && data[3] == 3) {
		data[2] = 24;
	}
	AllocateItemRecords(object, length / 6U);
	if (!object->valid()) {
		link.ptr()->next = 0;
		return;
	}
	Item_setGameType(*object, game);
	if (length == 6) {
		MoveFarMemory(ITEM_DATA(object->off), data, 6);
		if ((uint16_t)GetItemRecordCount(CLASS_FLAGS(*object)) != 1) {
			ReportInvalidSaveGame();
		}
	} else if (length == 12) {
		MoveFarMemory(ITEM_DATA(object->off), data, 4);
		MoveFarMemory(ITEM(object->ptr()->data.extra), data + 4, 8);
		if ((uint16_t)GetItemRecordCount(CLASS_FLAGS(*object)) != 2) {
			ReportInvalidSaveGame();
		}
	} else {
		MoveFarMemory(ITEM_DATA(object->off), data, 4);
		extra = object->ptr()->data.extra;
		MoveFarMemory(ITEM(extra), data + 4, 6);
		MoveFarMemory(ITEM(ITEM(extra)->data.extra), data + 10, 8);
		if ((uint16_t)GetItemRecordCount(CLASS_FLAGS(*object)) != 3) {
			ReportInvalidSaveGame();
		}
	}
	object->ptr()->next = 0;
	link.ptr()->next = object->off;
	if (IsOnMap(object)) {
		Item_setLocationKind(object, mode);
	}
}

/* Passes over the rest of a list to the 0 that ends it. */
static void SkipItemTree(int16_t file)
{
	uint8_t length;
	uint8_t data[18];

	do {
		if (DosRead(file, -INT32_C(1), INT32_C(1), &length) != INT32_C(1) || length > sizeof data) {
			ReportInvalidSaveGame();
		}
		if (length >= 6) {
			DosRead(file, -INT32_C(1), length, data);
		}
	} while (length != 0);
}

/* Reads what WriteItemTree wrote: into object's contents when mode is LOCATION_CONTAINED, else after
 * object, placed in region slot mode. */
void ReadItemTree(objref *object, int16_t file, int16_t mode)
{
	objref link, parent, root;
	uint8_t length;
	GameType game = PlayedGame();

	if (mode == LOCATION_CONTAINED) {
		parent = *object;
		root = parent;
		link.off = Item_getExtraRecord(object);
	} else {
		link = *object;
		parent.off = 0;
		root.off = 0;
	}
	for (;;) {
		if (DosRead(file, -INT32_C(1), INT32_C(1), &length) != INT32_C(1)) {
			ReportInvalidSaveGame();
		}
		if (root.type() == TYPE_OLD_MAN_WITH_CANE) {
		}
		if (length >= GAME_MARKER && length <= GAME_MARKER + GAME_SI) {
			game = (GameType)(length - GAME_MARKER);
		} else if (length == 0 || length == 1) {
			if (parent == root) {
				return;
			}
			link.ptr()->next = 0;
			link = parent;
			parent = Item_getContainer(&parent);
		} else if ((int16_t)length == 6 || (int16_t)length == 12 || (int16_t)length == 18) {
			if (root.type() == TYPE_OLD_MAN_WITH_CANE && RepairsSavedShapes()) {
				FixSavedShape = 1;
			}
			ReadItemRecord(object, file, length, link, mode, game);
			if (!object->valid()) {
				/* out of item records */
				SkipItemTree(file);
				return;
			}
			game = PlayedGame();
			link = *object;
			if (parent.valid()) {
				Item_setContainer(object, parent);
			}
			if (GetContainedItem(object).valid()) {
				parent = *object;
				link.off = Item_getExtraRecord(object);
			}
		} else {
			ReportInvalidSaveGame();
			return;
		}
	}
}

void RestoreAvatarMana()
{
	Npc_setMana(&AvatarRef, Npc_getMagic(&AvatarRef));
}

extern "C" void ResetItemovr1Globals(void)
{
	MlmFileName = "mlm.txt";
	FixSavedShape = 0;
}
