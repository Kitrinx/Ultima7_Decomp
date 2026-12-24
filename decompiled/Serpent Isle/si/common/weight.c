/* Serpent Isle SI.EXE, overlay segment 255 (file offsets 0x06ed80 to 0x06f058, 728 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "dosio.h"
#include "item.h"
#include "memapi.h"
#include "npcref.h"
#include "type.h"
#include "typelist.h"

#define TYPE_COUNT 1024

/* weight and bulk of a type */
struct WeightVolume {
	unsigned char weight;
	unsigned char bulk;
};

WeightVolume far *TypeWeightVolumes;

inline char IsTypeClass(NPCRef r, int typeClass)
{
	return gItemTypeInfo[r.type()].typeClass == typeClass;
}

int far GetItemTypeWeight(int type)
{
	return TypeWeightVolumes[type].weight;
}

/* a stack weighs its quantity times its type's weight, a tenth of that for coins and reagents */
int far Item_getWeight(objref item)
{
	unsigned type;
	char stackable;
	int weight;

	type = item.type();
	stackable = gItemTypeInfo[type].typeClass == TYPE_CLASS_QUANTITY;
	weight = GetItemTypeWeight(type);
	if (stackable) {
		weight *= Item_getQuantity(&item);
		if (type == TYPE_GOLD_COINS || type == TYPE_REAGENT || type == TYPE_MONITOR_MONEY
			|| type == TYPE_FAWN_MONEY || type == TYPE_MOON_MONEY)
			weight /= 10;
		if (weight == 0)
			weight = 1;
	}
	return weight;
}

int far GetItemTypeBulk(int type)
{
	return TypeWeightVolumes[type].bulk;
}

void far LoadWgtVol(char far *name)
{
	int fd;

	TypeWeightVolumes = (WeightVolume far *) AllocateFarHeap(TYPE_COUNT * sizeof(WeightVolume), 0);
	if (TypeWeightVolumes == 0)
		ReportError(0xeb01);
	fd = DosOpen(name);
	if (fd < 0)
		ReportError(0xeb02);
	DosRead(fd, 0L, TYPE_COUNT * sizeof(WeightVolume), TypeWeightVolumes);
	DosClose(fd);
}

int far DetermineWeightOfContents(objref item)
{
	int weight = 0;

	if (item.valid() && (IsTypeClass(item, TYPE_CLASS_HUMAN) || item.isContainer())) {
		objref child = GetContainedItem(&item);

		while (child.valid()) {
			weight += Item_getWeight(child);
			weight += DetermineWeightOfContents(child);
			child = child.next();
		}
	}
	return weight;
}

int far DetermineBulkOfContents(objref item)
{
	int bulk = 0;

	if (item.valid() && (IsTypeClass(item, TYPE_CLASS_HUMAN) || item.isContainer())) {
		objref child = GetContainedItem(&item);

		while (child.valid()) {
			bulk += GetItemTypeBulk(child.type());
			child = child.next();
		}
	}
	return bulk;
}
