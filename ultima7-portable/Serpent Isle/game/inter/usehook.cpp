/* Serpent Isle SI.EXE, overlay segment 299 (file offsets 0x080e10 to 0x0811fb, 1003 bytes).
 * Borland C++ 2.0 -mm -O -P -Y rebuilds it byte for byte as C++.
 */

/* path: usehook.c */
#include "u7port.h"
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

inline uint8_t IsUnconscious(objref &ref) { return IsNpcUnconscious(&ref); }
inline uint8_t IsAvatar(objref &ref) { return Item_isAvatar(&ref); }
inline int16_t NpcNumber(objref &ref) { return Item_getNpcNumber(&ref); }
inline uint8_t IsUnconscious(objref &&ref) { return IsUnconscious(ref); }
inline uint8_t IsAvatar(objref &&ref) { return IsAvatar(ref); }
inline int16_t NpcNumber(objref &&ref) { return NpcNumber(ref); }

/* usable numbers: NPCs 0 to 255 have theirs from NPC_USABLES on */
#define NPC_USABLES     0x400
#define NPC_USABLES_END 0x500
#define BOOK_USABLE     0x638
#define OINK_USABLE     0x63d

extern uint16_t &LastUsecodeFunction;

int16_t TelekinesisUsable = -1;
int8_t UsableRunning = 0;

/* Run usecode function func for an item, or the item's own function when func is -1. */
int8_t RunUsable(uint8_t event, int16_t item, uint16_t func)
{
	if (SaveLoadActive)
		return 0;

	UsecodeRoutine code;
	ValueStack stack;
	CallStack calls;
	uint16_t mem;

	mem = NearMemory.getNearFree();
	if (mem < 3500)
		DebugPrintf("\rLow Mem!! %d", mem);
	if (mem < 3000)
		return 0;
	if (func == (uint16_t)-1) {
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
				if ((uint16_t)NpcNumber(item) >= FIRST_MONSTER_NUMBER) {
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
	if (func == (uint16_t)TelekinesisUsable)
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
	if (func == (uint16_t)TelekinesisUsable)
		TelekinesisUsable = -1;
	UsableRunning = 0;
	return 1;
}

/* Whether usecode function func exists. */
uint8_t HasUsable(uint16_t func)
{
	UsecodeRoutine code;

	return code.load(func);
}

extern "C" void ResetUsehookGlobals(void)
{
	TelekinesisUsable = -1;
	UsableRunning = 0;
	LastUsecodeFunction = 0;
}
