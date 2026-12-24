/* Serpent Isle SI.EXE, overlay segment 228 (file offsets 0x0610e0 to 0x0611a9, 201 bytes).
 * Borland C++ 2.0 -mm -O -G -P -d rebuilds it byte for byte as C++.
 */

#include <dos.h>
#include <string.h>
#include "u7event.h"
#include "item.h"
#include "type.h"
#include "gumpmgr.h"
#include "sprite.h"
#include "look.h"

#define TYPE_CLASS(rec) (gItemTypeInfo[(rec).type()].typeClass)

/* bark the name of the item PickWorldItem returns */
void far LookAtItem(void)
{
	objref obj;
	unsigned char quantity;
	int type;
	unsigned char counted;

	if (!PickWorldItem(&obj)) {
		MouseState unusedState;

		if (obj.valid()) {
			type = obj.type();
			counted = TYPE_CLASS(obj) == TYPE_CLASS_QUANTITY;
			if (!counted)
				quantity = 0;
			else
				quantity = Item_getQuantity(&obj);
			LookScanner name;
			ProduceItemDisplayName(name.text, &objref(obj.off), quantity);
			SpriteManager_barkOnItem(&gSpriteManager, obj, name.text, 0, 15, 1);
		}
	}
}
