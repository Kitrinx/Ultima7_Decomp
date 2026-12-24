/* Serpent Isle SI.EXE, overlay segment 299 (file offsets 0x080e10 to 0x0811fb, 1003 bytes).
 * Borland C++ 2.0 -mm -O -P -Y rebuilds it byte for byte as C++.
 */

/* path: usehook.c */
#include <alloc.h>
#include "item.h"
#include "u7event.h"
#include "colbuf.h"
#include "debug.h"
#include "ucstack.h"
#include "routine.h"
#include "sprite.h"
#include "inter.h"
#include "npcref.h"
#include "tools.h"
#include "u7ibuf.h"
#include "memfree.h"
#include "keywords.h"
#include "ucctrl.h"
#include "type.h"
#include "savegame.h"
#include "typelist.h"

inline unsigned char IsUnconscious(objref &ref) { return IsNpcUnconscious(&ref); }
inline unsigned char IsAvatar(objref &ref) { return Item_isAvatar(&ref); }
inline int NpcNumber(objref &ref) { return Item_getNpcNumber(&ref); }

/* usable numbers: NPCs 0 to 255 have theirs from NPC_USABLES on */
#define NPC_USABLES     0x400
#define NPC_USABLES_END 0x500
#define BOOK_USABLE     0x638
#define OINK_USABLE     0x63d

unsigned LastUsecodeFunction;

int TelekinesisUsable = -1;
char UsableRunning = 0;

/* Run usecode function func for an item, or the item's own function when func is -1. */
char RunUsable(unsigned char event, int item, unsigned func)
{
	if (SaveLoadActive)
		return 0;

	UsecodeRoutine code;
	ValueStack stack;
	CallStack calls;
	unsigned mem;

	mem = coreleft();
	if (mem < 3500)
		DebugPrintf("\rLow Mem!! %d", mem);
	if (mem < 3000)
		return 0;
	if (func == -1) {
		if (objref(item).isNpc()) {
			if (event == EVENT_ACTION && IsUnconscious(item)) {
				return 0;
			}
			if (GameInput.isGumpMode() && !IsAvatar(item) && event != 8) {
				return 0;
			}
			if (OinkMode && NpcNumber(item) != 26)
				func = OINK_USABLE;
			else {
				if ((unsigned)NpcNumber(item) >= FIRST_MONSTER_NUMBER) {
					func = objref(item).type();
				} else {
					func = NpcNumber(item) + NPC_USABLES;
				}
			}
		} else {
			func = objref(item).type();
		}
	}
	objref obj = item;
	if (obj.type() == TYPE_BOOK) {
		if (Item_getQuality(&obj) >= 100 && Item_getQuality(&obj) <= 150)
			func = BOOK_USABLE;
		if (Item_getQuality(&obj) >= 151 && Item_getQuality(&obj) <= 255)
			func = 1595;
	} else if (obj.type() == TYPE_SERPENT_BOOK && Item_getQuality(&obj) >= 211)
		func = 1578;
	if (func == TelekinesisUsable)
		event = EVENT_ACTION;
	/* one function at a time */
	if (UsableRunning)
		HaltWithMessage(__FILE__, 204, "id = %d, source = %d", func, event);
	UsableRunning = 1;
	LastUsecodeFunction = func;
	if (!code.load(func)) {
		UsableRunning = 0;
		return 0;
	}
	SpriteManager_stopItemSprites(&gSpriteManager, item, 1);
	UC_Interpret(&code, &stack, &calls, ChosenAnswer, item, event);
	if (func == TelekinesisUsable)
		TelekinesisUsable = -1;
	UsableRunning = 0;
	return 1;
}

/* Whether usecode function func exists. */
unsigned char HasUsable(unsigned func)
{
	UsecodeRoutine code;

	return code.load(func);
}
