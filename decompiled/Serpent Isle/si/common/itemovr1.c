/* Serpent Isle SI.EXE, resident segment 78 (file offsets 0x030d53 to 0x03199f, 3148 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Z rebuilds it byte for byte as C++.
 */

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

/* Saved records omit the live next link. */
#define ITEM_DATA(off) MK_FP(ItemBufferSegment, (off) + sizeof(int))
#define CONTENTS(off) ((Contents far *)MK_FP(ItemBufferSegment, off))
#define ITEM_TYPE(rec) ((rec)->typeFrame & 0x3ff)
#define TYPE_CLASS(rec) (gItemTypeInfo[ITEM_TYPE(rec)].typeClass)
#define CLASS_FLAGS(rec) (ItemTypeClassFlags[TYPE_CLASS(rec)])
#define HAS_CONTENTS(rec) ((char)(CLASS_FLAGS(rec) & CLASS_CONTENTS))
#define IS_NPC(rec) ((char)((CLASS_FLAGS(rec) & CLASS_NPC) != 0))
#define FRAME(rec) (((rec)->typeFrame & 0x7c00) >> 10)

#define MAX_STACK 100

struct Contents {
	int first;
};

extern int NpcItemRefs[];

inline unsigned char IsInContainer(objref *r)
{
	ItemInfo info = GetItemZAndStuff(r);

	return info.kind() >= LOCATION_CONTAINED;
}

char *MlmFileName = "mlm.txt";
static int FixSavedShape = 0;

/* Moves all of source's contents into dest when dest holds nothing; an NPC source loses its
 * equipment slots too. */
char far MoveContents(objref *source, objref *dest)
{
	int from, to;
	objref current;
	int npc, i;

	if (HAS_CONTENTS(ITEM(source->off)) && HAS_CONTENTS(ITEM(dest->off))) {
		from = ITEM(source->off)->data.extra;
		to = ITEM(dest->off)->data.extra;
		if (IS_NPC(ITEM(source->off))) {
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

unsigned char far CloneItem(objref *source)
{
	objref copy;
	unsigned saved;
	int npc;

	if (IS_NPC(ITEM(source->off))) {
		CreateNpc(&copy, TypeFrame(ITEM(source->off)->typeFrame), 0, 0, 0);
		npc = Item_getNpcNumber(&copy);
		saved = GetCachedNpcBuffer(&NpcPool, npc)->nextFree;
		MoveFarMemory(GetCachedNpcBuffer(&NpcPool, npc), /* The Pascal call fetches the destination NPC buffer first. */
			GetCachedNpcBuffer(&NpcPool, NPCRef(*source).number()), sizeof(struct NpcBuffer));
		GetCachedNpcBuffer(&NpcPool, npc)->nextFree = saved;
		NpcItemRefs[npc] = copy.off;
		if (!Item_detach(&copy)) {
			copy.off = 0;
		}
	} else {
		CreateItem(&copy, TypeFrame(ITEM(source->off)->typeFrame));
	}
	if (copy.valid()) {
		SetItemZAndStuff(&copy, GetItemZAndStuff(source));
		Item_setHitPoints(&copy, Item_getHitPoints(source));
		Item_storeQuantity(&copy, (unsigned char)Item_getQuantity(source));
		Item_setQuality(&copy, (unsigned char)Item_getQuality(source));
		Item_setQualityFlags(&copy, Item_getQualityFlags(source));
		Item_setQualityFlags(&copy, Item_getQualityFlags(&copy) & ~0x20);
		if (Item_isOkayToTake(source)) {
			Item_setOkayToTake(&copy);
		}
		return 1;
	}
	return 0;
}

/* Whether second can join first's stack: the same quantity type and frame (unless the frame shows
 * the quantity), and at most MAX_STACK together. */
unsigned char far CanStackWith(objref *first, objref second)
{
	int type = ITEM_TYPE(ITEM(first->off));
	int quantity;

	if (gItemTypeInfo[type].typeClass == TYPE_CLASS_QUANTITY && ITEM_TYPE(ITEM(second.off)) == type &&
		(HasQuantityFrames(type) || FRAME(ITEM(first->off)) == FRAME(ITEM(second.off)))) {
		quantity = (unsigned char)Item_getQuantity(first) + (unsigned char)Item_getQuantity(&second);
		if (quantity <= MAX_STACK) {
			return 1;
		}
	}
	return 0;
}

unsigned char far PlaceDraggedInContainer(objref *object, objref container)
{
	object->off = DetachedItems.off;
	if (object->valid() && container.valid()) {
		DetachedItems.off = ITEM(object->off)->next;
		objref last = GetContainedItem(&container);
		if (!last.valid()) {
			Item_linkIntoContainer(object, container);
		} else {
			Item_setLocationKind(object, LOCATION_CONTAINED);
			Item_setContainer(object, container);
			while (last.next().valid()) {
				last = last.next();
			}
			ITEM(last.off)->next = object->off;
			ITEM(object->off)->next = 0;
		}
		return 1;
	}
	return 0;
}

/* A length byte, then the item's records less the first one's next link: 6, 12 or 18 bytes. */
void far WriteItemRecord(objref *object, int file)
{
	unsigned char length;
	int extra;

	switch (CLASS_FLAGS(ITEM(object->off)) & CLASS_RECORDS) {
	case 0:
		length = 6;
		DosWrite(file, -1L, 1L, &length);
		DosWrite(file, -1L, 6L, ITEM_DATA(object->off));
		break;
	case 1:
	case 2:
		length = 12;
		DosWrite(file, -1L, 1L, &length);
		DosWrite(file, -1L, 4L, ITEM_DATA(object->off));
		extra = ITEM(object->off)->data.extra;
		DosWrite(file, -1L, 8L, ITEM(extra));
		break;
	case 3:
		length = 18;
		DosWrite(file, -1L, 1L, &length);
		DosWrite(file, -1L, 4L, ITEM_DATA(object->off));
		extra = ITEM(object->off)->data.extra;
		DosWrite(file, -1L, 6L, ITEM(extra));
		extra = ITEM(extra)->data.extra;
		DosWrite(file, -1L, 8L, ITEM(extra));
		break;
	}
}

/* Writes the list from object on, contents depth first, NPCs and type class 0 skipped. A 1 closes a
 * container's contents and a 0 ends the list. */
void far WriteItemTree(objref *object, int file)
{
	unsigned char marker, contained;
	objref child, parent, root;

	if (IsInContainer(object)) {
		root = Item_getContainer(object);
	} else {
		root.off = 0;
	}
	while (object->valid()) {
		if (IS_NPC(ITEM(object->off)) || (char)(TYPE_CLASS(ITEM(object->off)) == TYPE_CLASS_NONE)) {
			object->off = ITEM(object->off)->next;
		} else {
			WriteItemRecord(object, file);
			child = GetContainedItem(object);
			if (child.valid()) {
				*object = child;
			} else {
				contained = IsInContainer(object);
				parent = Item_getContainer(object);
				for (object->off = ITEM(object->off)->next;
					!object->valid();
					object->off = ITEM(object->off)->next) {
					if (contained && parent != root) {
						marker = 1;
						DosWrite(file, -1L, 1L, &marker);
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
	DosWrite(file, -1L, 1L, &marker);
}

void far ReadItemRecord(objref *object, int file, int length, objref link, int mode)
{
	int extra;
	unsigned char data[18];

	DosRead(file, -1L, length, data);
	if (FixSavedShape && data[2] == 207 && data[3] == 3) {
		data[2] = 24;
	}
	AllocateItemRecords(object, length / 6U);
	if (!object->valid()) {
		return;
	}
	if (length == 6) {
		MoveFarMemory(ITEM_DATA(object->off), data, 6);
		if ((unsigned)GetItemRecordCount(CLASS_FLAGS(ITEM(object->off))) != 1) {
			ReportInvalidSaveGame();
		}
	} else if (length == 12) {
		MoveFarMemory(ITEM_DATA(object->off), data, 4);
		MoveFarMemory(ITEM(ITEM(object->off)->data.extra), data + 4, 8);
		if ((unsigned)GetItemRecordCount(CLASS_FLAGS(ITEM(object->off))) != 2) {
			ReportInvalidSaveGame();
		}
	} else {
		MoveFarMemory(ITEM_DATA(object->off), data, 4);
		extra = ITEM(object->off)->data.extra;
		MoveFarMemory(ITEM(extra), data + 4, 6);
		MoveFarMemory(ITEM(ITEM(extra)->data.extra), data + 10, 8);
		if ((unsigned)GetItemRecordCount(CLASS_FLAGS(ITEM(object->off))) != 3) {
			ReportInvalidSaveGame();
		}
	}
	ITEM(object->off)->next = 0;
	ITEM(link.off)->next = object->off;
	if (IsOnMap(object)) {
		Item_setLocationKind(object, mode);
	}
}

/* Reads what WriteItemTree wrote: into object's contents when mode is LOCATION_CONTAINED, else after
 * object, placed in region slot mode. */
void far ReadItemTree(objref *object, int file, int mode)
{
	objref link, parent, root;
	unsigned char length;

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
		if (DosRead(file, -1L, 1L, &length) != 1L) {
			ReportInvalidSaveGame();
		}
		if (ITEM_TYPE(ITEM(root.off)) == 581) {
		}
		if (length == 0 || length == 1) {
			if (parent == root) {
				return;
			}
			ITEM(link.off)->next = 0;
			link = parent;
			parent = Item_getContainer(&parent);
		} else if ((int)length == 6 || (int)length == 12 || (int)length == 18) {
			if (ITEM_TYPE(ITEM(root.off)) == 581) {
				FixSavedShape = 1;
			}
			ReadItemRecord(object, file, length, link, mode);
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

void far RestoreAvatarMana()
{
	GetNpcBufferForIbo(&AvatarRef)->mana =
		(GetNpcBufferForIbo(&AvatarRef)->magic & 0x1f) | (GetNpcBufferForIbo(&AvatarRef)->mana & 0xe0);
}
