/* Serpent Isle SI.EXE, overlay segment 308 (file offsets 0x0866e0 to 0x086ff1, 2321 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include <stdio.h>
#include "plat.h"
#include "itemrec.h"
#include "objref.h"
#include "ucvalue.h"
#include "uclist.h"
#include "type.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "u7event.h"
#include "debug.h"
#include "sprite.h"
#include "barge.h"
#include "camera.h"
#include "palctrl.h"
#include "party.h"
#include "search.h"
#include "wihh.h"
#include "legalmov.h"
#include "mapview.h"
#include "partymov.h"
#include "usehook.h"
#include "u7sound.h"
#include "npcref.h"
#include "gametype.h"
#include "rules.h"
#include "typelist.h"

int16_t InfravisionEnabled = 0;

/* Usecode engine calls: args - 1 is the first argument, ret takes the result. */

/* 0x82: an item was lit or put out; mark whether its holder carries light */
void UC_SetLight(Value *args)
{
	int16_t lights = 0;
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;
	uint8_t lit = ARG(args - 2, 1);
	AreaSearch items;
	objref owner;

	owner = objref(Item_getContainer(&ref).off);
	if (owner.valid())
		FindItemInContainer(&items, owner, FIND_TOP_LEVEL_ONLY, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	if (owner.isBody() && owner.valid()) {
		while (items.current.valid()) {
			if ((uint8_t)ShapeInfo(items.current.type())->light)
				lights++;
			FindItem(&items);
		}
		if (!lit && lights > 0)
			lights--;
		if (lights != 0)
			Item_setCarriesLight(&owner);
		else
			Item_clearCarriesLight(&owner);
	}
}

void UC_SetInfravision(Value *args)
{
	int16_t object = ARG(args - 1, 1);
	int16_t enabled = ARG(args - 2, 1);

	if (enabled)
		InfravisionEnabled = 1;
	else
		InfravisionEnabled = 0;
}

/* 0x6d: whether the whole party stands on the avatar's barge */
void UC_OnBarge(Value *, Value *ret)
{
	objref barge = FindBargeUnder(AvatarRef);

	if (!barge.valid()) {
		ret->appendInt(0);
		return;
	}
	for (int16_t i = PartySize - 1; i >= 0; i--) {
		if (!(FindBargeUnder(PartyMembers[i]) == barge)) {
			ret->appendInt(0);
			return;
		}
	}
	ret->appendInt(1);
}

/* 0x2d */
void UC_GetMusicTrack(Value *, Value *ret)
{
	/* Black Gate also gives the deferred track, above the current one */
	if (PlayingBlackGate())
		ret->appendInt(CurrentMusic | DeferredMusic << 8);
	else
		ret->appendInt(CurrentMusic);
}

/* 0x2e: play a track, with a sprite over the item given */
void UC_PlayMusic(Value *args)
{
	int16_t track = ARG(args - 1, 1);
	int16_t object = ITEM_ARG(args - 2);

	PlayMusic(track);
	objref ref;
	ref = objref(object);
	if (ref.valid() && !(PlayedGame() == GAME_BG && ref.type() == TYPE_MYSTERIOUS_CRAFT))
		SpriteManager_playSpriteForItem(&gSpriteManager, object, 0, 0, -2, -2, 1048, 0, -1, 5);
}

/* 0x63: lay out the orrery's planets for a phase */
void UC_SetOrrery(Value *args)
{
}

/* Black Gate 0x63: lay out the planets around the Britannia model for a phase */
void UC_BgSetOrrery(Value *args)
{
	AreaSearch items;
	Coord nearX = ARG(args - 1, 1);
	Coord nearY = ARG(args - 1, 2);

	if (!(int16_t)(uint8_t)FindNearestItem(&items, nearX, nearY, 25, FIND_INCLUDE_HIDDEN,
		TYPE_ORRERY_PLANET_BRITANNIA, FIND_ANY_QUALITY, FIND_ANY_FRAME))
		CheatPrintfWait("Called orrery code but there's no britannia near.");
	int16_t phase = ARG(args - 2, 1);
	Coord x = Item_getX(items.current);
	Coord y = Item_getY(items.current);
	objref planets[8];
	TypeFrame appearance;
	appearance.setType(TYPE_ORRERY_PLANET);
	FindItemInArea(&items, x - 25, y - 25, x + 25, y + 25, 0, TYPE_ORRERY_PLANET, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (items.current.valid()) {
		if (items.current.frame() != 8) {
			Item_delete(&items.current);
			FindItemInArea(&items, x - 25, y - 25, x + 25, y + 25, 0, TYPE_ORRERY_PLANET, FIND_ANY_QUALITY,
				FIND_ANY_FRAME);
		} else {
			FindItem(&items);
		}
	}
	char positions[8][10][2] = {
		{ {2, -3}, {3, -1}, {3, 1}, {1, 3}, {-2, 3}, {-4, 1}, {-4, -1}, {-4, -2}, {-3, -3}, {0, -4} },
		{ {3, -3}, {4, -1}, {3, 2}, {1, 4}, {-2, 4}, {-5, 1}, {-5, -1}, {-4, -3}, {-3, -4}, {0, -5} },
		{ {1, -6}, {-5, -3}, {-3, 4}, {4, 3}, {5, -2}, {-5, -3}, {-3, 4}, {4, 3}, {5, -2}, {1, -6} },
		{ {6, -2}, {3, 6}, {-5, 4}, {-5, -3}, {5, -4}, {6, 3}, {-3, 6}, {-6, 1}, {-3, -5}, {1, -6} },
		{ {7, -1}, {7, 2}, {2, 7}, {-4, 6}, {-7, 2}, {-7, -2}, {-6, -4}, {-5, -5}, {-1, -7}, {1, -7} },
		{ {8, 1}, {4, 7}, {-2, 8}, {-7, 4}, {-8, 1}, {-7, -4}, {-5, -6}, {-3, -7}, {0, -8}, {1, -8} },
		{ {-4, 8}, {-8, 4}, {-9, 1}, {-9, -1}, {-8, -4}, {-7, -6}, {-7, -6}, {-4, -8}, {-1, -9}, {1, -9} },
		{ {9, -2}, {8, 5}, {2, 9}, {-4, 9}, {-8, 6}, {-10, 1}, {-10, -2}, {-8, -6}, {-5, -9}, {-1, -10} }
	};
	for (int16_t planet = 0; planet <= 7; planet++) {
		appearance.setFlipFrame(planet);
		CreateItem(&planets[planet], appearance,
			x + positions[planet][phase][0], y + positions[planet][phase][1], 0);
	}
}

/* 0x62: whether a roof is overhead */
void UC_IsPcInside(Value *, Value *ret)
{
	ret->appendInt(CeilingZ != 15);
}

/* 0x64 */
void UC_SetPaletteFadedIn()
{
	MarkPaletteFadedIn();
	MarkPaletteFadedIn();
}

/* 0x67: whether the avatar wears the Fellowship medallion */
void UC_WearingFellowship(Value *, Value *ret)
{
	objref ref = PlayingBlackGate() ? GetItemInBgSlot(AvatarRef, 4) : GetItemInSlot(AvatarRef, 4);

	ret->appendInt(ref.type() == TYPE_AMULET && ref.frame() == 1);
}

/* 0x68 */
void UC_MouseExists(Value *, Value *ret)
{
	ret->appendInt(MouseExists());
}

/* 0x90: whether the terrain at a position is water */
void UC_IsWater(Value *args, Value *ret)
{
	Coord x = ARG(args - 1, 1);
	Coord y = ARG(args - 1, 2);
	int16_t dx = x - ResidentX;
	int16_t dy = y - CellWindowY;
	uint16_t type = TypeFrame(TerrainCell(dy, dx)).type();

	ret->appendInt((int16_t)(uint8_t)ShapeInfo(type)->water != 0);
}

/* 0x95: the usable the next double-click runs */
void UC_Telekinesis(Value *args)
{
	TelekinesisUsable = ARG(args - 1, 1);
}

void PrintUsecodeNode(Node *node)
{
	char text[300];

	switch (node->type) {
	case NODE_CHAR:
		snprintf(text, sizeof text, "'%c',\r\n", (int8_t)node->integer());
		break;
	case NODE_INT:
		snprintf(text, sizeof text, "%d,\r\n", node->number);
		break;
	case NODE_TEXT:
		snprintf(text, sizeof text, "\"%s\",\r\n", node->text.str);
		break;
	default:
		snprintf(text, sizeof text, "Uninitialized\r\n");
	}
	plat_log(text);
}

void PrintUsecodeList(Value *value)
{
	int16_t count = LinkList_count(value);

	for (int16_t i = 1; i <= count; i++)
		PrintUsecodeNode(GetListNode(value, i));
}

/* 0x4e */
void UC_DoNothing()
{
}

/* 0x6b: an item's frame with its flip bit */
void UC_GetItemFrameRot(Value *args, Value *ret)
{
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;

	ret->appendInt(Item_typeFrame(ref).flipFrame());
}

/* 0x6c */
void UC_SetItemFrameRot(Value *args)
{
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;

	Item_setFlipFrame(ref, ARG(args - 2, 1));
}

/* 0x3c: an NPC's alignment */
void UC_GetAlignment(Value *args, Value *ret)
{
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;

	if (ref.valid())
		ret->appendInt(GetAlignment(&ref));
	else
		ret->appendInt(0);
}

/* 0x3d */
void UC_SetAlignment(Value *args)
{
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;
	if (ref.valid())
		GetNpcBufferForIbo(&ref)->setAlignment(ARG(args - 2, 1));
}

/* 0x3e: move an item, or the whole party for UC_PARTY */
void UC_MoveObject(Value *args)
{
	int16_t object = ITEM_ARG(args - 1);
	objref ref = object;
	/* the party marker has no NPC record to test for death */
	if (ref.valid() && (object == UC_PARTY || !IsDead(&ref))) {
		Coord x = ARG(args - 2, 1);
		Coord y = ARG(args - 2, 2);
		Coord z = ARG(args - 2, 3);

		if (object == UC_PARTY) {
			TeleportParty(x, y, z);
		} else {
			Item_move(&ref, x, y, z);
		}
		CenterOnAvatar();
	}
}

/* 0x85: whether a type and frame fit at a position */
void UC_IsNotBlocked(Value *args, Value *ret)
{
	Coord x = ARG(args - 1, 1);
	Coord y = ARG(args - 1, 2);
	int16_t z = ARG(args - 1, 3);
	uint16_t type = ARG(args - 2, 1);
	uint16_t frame = ARG(args - 3, 1);
	TypeFrame appearance(type, frame);

	ret->appendInt(CanTypeMoveTo(x, y, z, appearance.bits));
}

extern "C" void ResetUccomm7Globals(void)
{
	InfravisionEnabled = 0;
}
