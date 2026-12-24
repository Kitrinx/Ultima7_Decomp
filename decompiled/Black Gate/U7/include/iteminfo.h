#ifndef ITEMINFO_H
#define ITEMINFO_H

struct objref;

/* An item's location kind, the low three bits of its placement byte. 0 to 3 are the region slot it
 * lies in on the map. */
#define LOCATION_LAST_REGION     3
#define LOCATION_OFF_MAP         4
#define LOCATION_DELETED         5
#define LOCATION_CONTAINED       6
#define LOCATION_EQUIPPED        7

/* In the placement byte: the item goes when its part of the map unloads. */
#define ITEM_TEMPORARY           0x08

/* bits of an item's quality flags */
#define QUALITY_INVISIBLE       0x01
#define QUALITY_STEP_TOGGLE     0x04    /* which leg steps next, or an animation running backwards */
#define QUALITY_OKAY_TO_TAKE    0x08
#define QUALITY_NO_SETTLE       0x10    /* stays up when what is under it goes */
#define QUALITY_BUSY            0x20
#define QUALITY_WEAPON_READY    0x40
#define QUALITY_CARRIES_LIGHT   0x80

/* An item's placement byte: kind in the low 3 bits, z in the high nibble. */
struct far ItemInfo {
	unsigned char flags;
	ItemInfo() {}
	ItemInfo(unsigned char n) { flags = n; }
	unsigned char z() { return (unsigned char)(flags & 0xf0) >> 4; }
	unsigned char kind() { return (int)flags & 7; }
};
extern ItemInfo far GetItemZAndStuff(objref *ref);

/* An item's z, from its placement byte. */
inline unsigned Item_getZ(objref *ref) { return GetItemZAndStuff(ref).z(); }

#endif
