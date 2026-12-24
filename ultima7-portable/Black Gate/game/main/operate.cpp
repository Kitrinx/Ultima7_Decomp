/* Black Gate U7.EXE, overlay segment 248 (file offsets 0x074ec0 to 0x07543e, 1406 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include "u7port.h"
#include "iteminfo.h"
#include "item.h"
#include "coord.h"
#include "collide.h"
#include "sortitem.h"
#include "npcpath.h"
#include "type.h"
#include "u7ibuf.h"
#include "legalmov.h"
#include "actitem.h"
#include "movepath.h"
#include "typelist.h"

#define IS_SOLID(rec) ((int8_t) gItemTypeInfo[(rec).type()].solid)

/* Where to stand to operate a type, and which way to face. */
struct OperateSpot {
	int8_t dx;
	int8_t dy;
	int8_t dz;
	uint8_t dir;
};

/* The types that can be operated; the spots for entry n run from OperateSpotStarts[n] up to
 * OperateSpotStarts[n + 1]. Each spot's comment names its type. */
static const int16_t OperableTypes[70] = {
	TYPE_BELLOWS, TYPE_ANVIL, TYPE_WATER_TROUGH_NS, TYPE_BUCKET, TYPE_BOOK, TYPE_TOMBSTONE, TYPE_WELL,
	TYPE_BED_NS, TYPE_FOOD, TYPE_PLATE, TYPE_BED_EW, TYPE_LAMP_POST, TYPE_CAULDRON, TYPE_POTION, TYPE_FIREPIT,
	TYPE_SWORD_BLANK, TYPE_SWORD_2H, TYPE_ARCHERY_TARGET, TYPE_BOW, TYPE_FENCING_DUMMY, TYPE_ARROW, TYPE_LOOM,
	TYPE_SPINNING_WHEEL, TYPE_SHEARS, TYPE_CLOTH, TYPE_SPINDLE_OF_THREAD, TYPE_BALE_OF_WOOL, TYPE_PANTS,
	TYPE_TABLE_3x5x2, TYPE_HAMMER, TYPE_TONGS, TYPE_TABLE_2x4x2, TYPE_TABLE_3x3x2, TYPE_TABLE_4x2x2,
	TYPE_STOVE, TYPE_POT, TYPE_EATING_UTENSILS, TYPE_BOTTLE, TYPE_JAR, TYPE_CUP, TYPE_KITCHEN_ITEM, TYPE_DOUGH,
	1024, TYPE_BAKING_HEARTH, TYPE_TABLE_3x2x2, TYPE_TABLE_1001, TYPE_DESK_EW, TYPE_DESK_ITEM, TYPE_PODIUM,
	TYPE_DRAWERS_NS, TYPE_CROPS, TYPE_DESK_NS, TYPE_PICK, TYPE_CHUNKS_OF_LEAD, TYPE_CHUNKS_OF_IRON,
	TYPE_LIT_LAMP_POST, TYPE_LIGHTSOURCE, TYPE_LIT_LIGHTSOURCE, TYPE_SPENT_LIGHTSOURCE, TYPE_OPEN_SHUTTER_EW,
	TYPE_CLOSED_SHUTTER_NS, TYPE_OPEN_SHUTTER_NS, TYPE_CLOSED_SHUTTER_EW, TYPE_TABLE_5x3x2,
	TYPE_GARGOYLE_FUTON_NS, TYPE_GARGOYLE_FUTON_EW, TYPE_FELLOWSHIP_ICON
};
static const uint8_t OperateSpotStarts[71] = {
	0, 1, 2, 4, 8, 12, 13, 14, 17, 21, 25, 28, 32, 36, 40, 44, 46, 48, 49, 51, 52, 54, 55, 56, 58, 60,
	62, 65, 69, 77, 81, 83, 89, 95, 101, 106, 110, 114, 118, 122, 126, 130, 134, 136, 137, 142, 149,
	157, 159, 160, 164, 166, 174, 178, 182, 186, 190, 194, 198, 202, 206, 210, 214, 218, 226, 229,
	232, 234
};
static const OperateSpot OperateSpots[270] = {
	{ 2, 0, 0, 6 }, /* 431 */
	{ 0, 1, 0, 0 }, /* 991 */
	{ 0, 1, 0, 0 }, { -1, 1, 0, 0 },    /* 719 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 810 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 642 */
	{ 0, -3, 0, 0 },    /* 715 */
	{ -6, -2, 0, 4 },   /* 470 */
	{ -1, 1, 0, 0 }, { 1, -1, 0, 6 }, { -3, -1, 0, 2 }, /* 1011 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 377 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 717 */
	{ 1, -1, 0, 6 }, { -1, -3, 0, 4 }, { -1, 1, 0, 0 }, /* 696 */
	{ 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 0, 0, 2 }, { 0, -1, 0, 4 },   /* 889 */
	{ 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 },   /* 995 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 340 */
	{ 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { -1, 1, 0, 0 }, { -2, 1, 0, 0 }, /* 739 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 668 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 602 */
	{ 3, -1, 0, 6 },    /* 735 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 597 */
	{ -2, 3, 0, 0 },    /* 860 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 722 */
	{ -1, 1, 0, 0 },    /* 261 */
	{ 1, 0, 0, 6 }, /* 651 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 698 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 851 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 654 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 1, -1, 0 }, /* 653 */
	{ 1, -1, -1, 6 }, { 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 1, -1, 0 },   /* 738 */
	{ 1, -4, 0, 6 }, { 1, -3, 0, 6 }, { 1, -2, 0, 6 }, { 1, -1, 0, 6 }, /* 971 */
	{ 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 }, { -2, 1, 0, 0 },
	{ 1, -1, -1, 6 }, { 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 1, -1, 0 },   /* 623 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 994 */
	{ 1, -3, 0, 6 }, { 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 },  /* 1003 */
	{ 0, 1, 0, 0 }, { -1, 1, 0, 0 },
	{ 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 },   /* 633 */
	{ -1, 1, 0, 0 }, { -2, 1, 0, 0 },
	{ 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 },   /* 1018 */
	{ -2, 1, 0, 0 }, { -3, 1, 0, 0 },
	{ 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 },   /* 872 */
	{ -2, 1, 0, 0 },
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 944 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 388 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 616 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 681 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 628 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 863 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 658 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 1024 */
	{ -1, 1, 0, 0 },    /* 831 */
	{ 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 },   /* 1000 */
	{ -2, 1, 0, 0 },
	{ 1, -3, 0, 6 }, { 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 },  /* 1001 */
	{ 0, 1, 0, 0 }, { -1, 1, 0, 0 }, { -2, 1, 0, 0 },
	{ 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 },   /* 407 */
	{ -1, 1, 0, 0 }, { -2, 1, 0, 0 }, { -3, 1, 0, 0 }, { -4, 1, 0, 0 },
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 },   /* 675 */
	{ -1, 0, 0, 2 },    /* 697 */
	{ 1, -3, 0, 6 }, { 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 },  /* 679 */
	{ 1, 0, 0, 6 }, { 0, 1, 0, 0 }, /* 423 */
	{ 1, -4, 0, 6 }, { 1, -3, 0, 6 }, { 1, -2, 0, 6 }, { 1, -1, 0, 6 }, /* 283 */
	{ 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 1, 0, 0 }, { -2, 1, 0, 0 },
	{ 1, 0, -1, 6 }, { 1, -1, -1, 6 }, { 0, 1, -1, 0 }, { -1, 1, -1, 0 },   /* 624 */
	{ 3, 0, -1, 6 }, { 0, 3, -1, 0 }, { -3, 0, -1, 2 }, { 0, -3, -1, 4 },   /* 915 */
	{ 3, 0, -1, 6 }, { 0, 3, -1, 0 }, { -3, 0, -1, 2 }, { 0, -3, -1, 4 },   /* 916 */
	{ 1, 0, 0, 6 }, { 0, 1, 0, 0 }, { -1, 0, 0, 2 }, { 0, -1, 0, 4 },   /* 526 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 336 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 338 */
	{ 1, 0, -1, 6 }, { 0, 1, -1, 0 }, { -1, 0, -1, 2 }, { 0, -1, -1, 4 },   /* 997 */
	{ -1, 1, -1, 0 }, { -2, 1, -1, 0 }, { -2, -1, -1, 4 }, { -1, -1, -1, 4 },   /* 372 */
	{ 1, -2, -1, 6 }, { 1, -1, -1, 6 }, { -1, -2, -1, 2 }, { -1, -1, -1, 2 },   /* 291 */
	{ 1, -2, -1, 6 }, { 1, -1, -1, 6 }, { -1, -2, -1, 2 }, { -1, -1, -1, 2 },   /* 322 */
	{ -2, 1, -1, 0 }, { -1, 1, -1, 0 }, { -1, -1, -1, 4 }, { -2, -1, -1, 4 },   /* 290 */
	{ 1, -2, 0, 6 }, { 1, -1, 0, 6 }, { 1, 0, 0, 6 }, { 0, 1, 0, 0 },   /* 890 */
	{ -1, 1, 0, 0 }, { -2, 1, 0, 0 }, { -3, 1, 0, 0 }, { -4, 1, 0, 0 },
	{ -1, 3, 0, 0 }, { 3, -1, 0, 6 }, { -3, 0, 0, 2 },  /* 312 */
	{ 3, 0, 0, 6 }, { 0, 3, 0, 4 }, { 0, -3, 0, 0 },    /* 363 */
	{ 4, 0, 0, 6 }, { 3, 0, 0, 6 }  /* 724 */
};

Operate UseSpotFinder;

/* Finds a free spot beside the target from which the NPC can operate it and starts the NPC
 * walking there. The spot and the way to face come back through spotX, spotY, spotZ and dir;
 * topType, unless -1, is a type that must also fit on top of the target in front of the spot. */
uint8_t Operate::findUseSpot(objref *npc, objref target, int16_t *spotX, int16_t *spotY, int16_t *spotZ,
	uint8_t *dir, int16_t topType)
{
	int16_t i, j, count, zlo, zhi, z, found, dz, startZ;
	Coord x, y, x0, y0;
	uint16_t type;

	x0 = Item_getX(*npc);
	y0 = Item_getY(*npc);
	startZ = Item_getZ(npc);
	RemoveTypeFromCollision(*npc);
	type = target.type();
	*spotX = Item_getX(target).value;
	*spotY = Item_getY(target).value;
	*spotZ = Item_getZ(&target);
	if (type == TYPE_CHAIR)
		count = 1;
	else {
		for (i = 0; i < 70; i++)
			if ((uint16_t)(OperableTypes[i]) == type)
				break;
		if (i == 70)
			return 0;
		count = OperateSpotStarts[i + 1] - OperateSpotStarts[i];
	}
	for (j = 0; j < count; j++) {
		x.value = *spotX;
		y.value = *spotY;
		if (type == TYPE_CHAIR) {
			x += DirDeltaX[(target.frame() & 3) * 2];
			y += DirDeltaY[(target.frame() & 3) * 2];
			zlo = 0;
			zhi = 0;
		} else if (type == TYPE_PODIUM) {
			if (target.frame() == 0) {
				x += -1;
				y += 0;
			} else if (target.frame() == 2) {
				x += -1;
				y += -1;
			} else
				return 0;
			zlo = *spotZ;
			zhi = *spotZ;
		} else {
			x += OperateSpots[OperateSpotStarts[i] + j].dx;
			y += OperateSpots[OperateSpotStarts[i] + j].dy;
			dz = OperateSpots[OperateSpotStarts[i] + j].dz;
			if (dz == 0) {
				zlo = *spotZ;
				zhi = *spotZ;
			} else if (dz == -1) {
				zlo = *spotZ - 2;
				zhi = *spotZ;
			} else if (dz == 1) {
				zlo = *spotZ;
				zhi = *spotZ + 2;
			}
		}
		if (zlo < 0)
			zlo = 0;
		if (zhi > 15)
			zhi = 15;
		found = 0;
		for (z = zlo; z <= zhi; z++) {
			if (CanTypeMoveTo(x, y, z, npc->ptr()->typeFrame)) {
				found = 1;
				break;
			}
		}
		if (found) {
			if (type == TYPE_CHAIR)
				*dir = (target.frame() & 3) * 2;
			else if (type == TYPE_PODIUM)
				*dir = target.frame() ? 4 : 2;
			else
				*dir = OperateSpots[OperateSpotStarts[i] + j].dir;
			if (topType == -1 || CanTypeMoveTo(x + DirDeltaX[*dir], y + DirDeltaY[*dir],
				Item_getZ(&target) + TypeNumber(type).height(), topType)) {
				if (StartPath(*npc, x, y, z, 100, DiscardedPathLength, 0) == 0) {
					StopPaths(*npc);
					*spotX = x.value;
					*spotY = y.value;
					*spotZ = z;
					if (IS_SOLID(*npc))
						AddTypeToCollision(x0, y0, startZ, npc->ptr()->typeFrame);
					return 1;
				}
			}
		}
	}
	if (IS_SOLID(*npc))
		AddTypeToCollision(x0, y0, startZ, npc->ptr()->typeFrame);
	return 0;
}

extern "C" void ResetOperateGlobals(void)
{
	memset(&UseSpotFinder, 0, sizeof(UseSpotFinder));
}
