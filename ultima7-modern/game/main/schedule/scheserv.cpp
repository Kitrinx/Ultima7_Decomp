/* Serpent Isle SI.EXE, overlay segment 271 (file offsets 0x074100 to 0x075e75, 7541 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "iteminfo.h"
#include "item.h"
#include "npcref.h"
#include "u7npc.h"
#include "u7manage.h"
#include "actutil.h"
#include "legalmov.h"
#include "sortitem.h"
#include "random.h"
#include "npcpath.h"
#include "sprite.h"
#include "actitem.h"
#include "text.h"
#include "script.h"
#include "coord.h"
#include "search.h"
#include "scheserv.h"
#include "movepath.h"
#include "rules.h"
#include "typelist.h"

/*
 * Wait tables: serve plates and food to diners seated at the inn, set out tableware, stir the cauldron
 * or clear plates and food away.
 */
void RunWaiterSchedule(objref *npc)
{
	int8_t result;
	NPCRef diner;
	int16_t types[4] = { TYPE_POT, TYPE_BOTTLE, TYPE_JAR, TYPE_CUP };
	int16_t tables[3] = { TYPE_TABLE_2x4x2, TYPE_TABLE_4x2x2, TYPE_TABLE_3x3x2 };    /* two tables and a small table */
	int16_t places[4] = { TYPE_TABLE_2x4x2, TYPE_TABLE_4x2x2, TYPE_TABLE_3x3x2, TYPE_STOVE };
	/* Black Gate's waiters also set out utensils, and only on its two big tables */
	int16_t bgTypes[5] = { 944, 388, 616, 681, 628 };
	int16_t bgPlaces[3] = { 1003, 1018, 872 };
	uint8_t bg = PlayingBlackGate();
	objref found;
	AreaSearch unusedSearch;
	int16_t place;

	switch (CUR_SCHED(npc).state) {
	case 0:
		Npc_pushSchedule(npc, WORK_GOTO_SCH_D, -1, -1, 0);
		break;
	case 1:
		if (RollChance(3)) {
			CUR_SCHED(npc).state = 0;
			Npc_pushSchedule(npc, WORK_CHECK_AREA, 1, -1, 0);
		} else {
			if (RollChance(2))
				CUR_SCHED(npc).state = 10;
			else {
				ScheduleSlot &slot = CUR_SCHED(npc);    /* Borland found the slot before rolling. */
				slot.state = (GenerateRandomIntegerInRange(3) + 2) * 10;
			}
			CUR_SCHED(npc).x = 0;
		}
		break;
	case 10:
		/* serve plates first, then food */
		if (CUR_SCHED(npc).x == 0)
			CUR_SCHED(npc).x = TYPE_PLATE;
		diner = FindUnservedDiner(npc, CUR_SCHED(npc).x);
		if (diner.valid()) {
			result = WalkBesideItem(npc, &diner, GetFacing(&diner));
			if (result == 0)
				CUR_SCHED(npc).state++;
		} else if (CUR_SCHED(npc).x == TYPE_PLATE)
			CUR_SCHED(npc).x = TYPE_FOOD;
		else
			CUR_SCHED(npc).state = 1;
		break;
	case 11:
		ContinueScheduleWalk(npc);
		break;
	case 12:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else
			PostScheduleScript(npc, MakeScript(SCRIPT_FACE, NPC(npc)->direction + 48, SCRIPT_END));
		break;
	case 13:
		if (RollChance(3)) {
			/* "Can I help thee?", "What wilt thou have?" and three more */
			SpriteManager_barkOnItem(&gSpriteManager, npc->off,
				GetGameText(1, GenerateRandomIntegerInRange(5) + 27), 0, 15, 0);
			PostScheduleScript(npc, MakeScript(SCRIPT_WAIT, 15, SCRIPT_READY_FRAME, SCRIPT_WAIT, 2, SCRIPT_END));
		} else
			PostScheduleScript(npc, MakeScript(SCRIPT_READY_FRAME, SCRIPT_WAIT, 2, SCRIPT_END));
		break;
	case 14:
		SetDownServing(npc, CUR_SCHED(npc).x);
		PostScheduleScript(npc, MakeScript(SCRIPT_READY_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
			SCRIPT_END));
		CUR_SCHED(npc).state = 10;
		break;
	case 20: {
		ScheduleSlot &slot = CUR_SCHED(npc);    /* Borland found the slot before rolling. */
		slot.y = bg ? bgTypes[GenerateRandomIntegerInRange(5)] : types[GenerateRandomIntegerInRange(4)];
		if (CUR_SCHED(npc).y == TYPE_POT)
			place = bg ? bgPlaces[GenerateRandomIntegerInRange(3)] : places[GenerateRandomIntegerInRange(4)];
		else
			place = bg ? bgPlaces[GenerateRandomIntegerInRange(2)] : tables[GenerateRandomIntegerInRange(3)];
		Npc_pushSchedule(npc, WORK_MOVE_ITEM, CUR_SCHED(npc).y, place, 0);
		break;
	}
	case 21:
		CUR_SCHED(npc).state = 1;
		break;
	case 30:
		Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_CAULDRON, -1, 0);
		break;
	case 31:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else {
			int16_t wait = GenerateRandomIntegerInRange(11) + 10;  /* Borland rolled before reading the facing. */
			PostScheduleScript(npc, MakeScript(SCRIPT_FACE, NPC(npc)->direction + 48, SCRIPT_WAIT, wait, SCRIPT_END));
		}
		break;
	case 32:
		CUR_SCHED(npc).state = 1;
		break;
	case 40:
		/* clear food first, then plates */
		if (CUR_SCHED(npc).x == 0)
			CUR_SCHED(npc).x = TYPE_FOOD;
		found = FindItemToClear(npc, CUR_SCHED(npc).x);
		if (found.valid() && WalkBesideItem(npc, &found, 8) == 0) {
			CUR_SCHED(npc).counter = Item_getZ(&found);
			CUR_SCHED(npc).state++;
		} else if (CUR_SCHED(npc).x == TYPE_FOOD)
			CUR_SCHED(npc).x = TYPE_PLATE;
		else
			CUR_SCHED(npc).state = 1;
		break;
	case 41:
		ContinueScheduleWalk(npc);
		break;
	case 42:
		if (CUR_SCHED(npc).counter >= 2)
			PostScheduleScript(npc, MakeScript(SCRIPT_FACE, NPC(npc)->direction + 48, SCRIPT_STAND_FRAME,
				SCRIPT_WAIT, 1, SCRIPT_READY_FRAME, SCRIPT_WAIT, 2, SCRIPT_END));
		else
			PostScheduleScript(npc, MakeScript(SCRIPT_FACE, NPC(npc)->direction + 48, SCRIPT_STAND_FRAME,
				SCRIPT_WAIT, 2, SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_END));
		break;
	case 43:
		/* a plate goes with the food on it */
		if (CUR_SCHED(npc).x == TYPE_PLATE)
			RemoveItemAhead(npc, TYPE_FOOD);
		RemoveItemAhead(npc, CUR_SCHED(npc).x);
		if (CUR_SCHED(npc).counter >= 2)
			PostScheduleScript(npc, MakeScript(SCRIPT_READY_FRAME, SCRIPT_WAIT, 1, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_END));
		else
			PostScheduleScript(npc, MakeScript(SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_END));
		break;
	case 44:
		CUR_SCHED(npc).state = 40;
		break;
	}
}

/*
 * A diner seated at the inn within 25 cells (sitting frame 10 or 26) with no serving of this kind
 * ahead, room ahead for one, and a free cell to either side of him to serve from.
 */
NPCRef FindUnservedDiner(objref *npc, TypeFrame &serving)
{
	int16_t frame;
	uint8_t dir;
	Coord x, y;
	NPCRef diner;
	uint16_t type;
	AreaSearch npcs;
	AreaSearch served;

	if (serving.flipped())
		frame = serving.frame();
	else
		frame = FIND_ANY_FRAME;
	type = serving.type();
	FindItemInArea(&npcs, Coord(Item_getX(*npc) - 25), Coord(Item_getY(*npc) - 25),
		Coord(Item_getX(*npc) + 25), Coord(Item_getY(*npc) + 25), FIND_NPC, FIND_ANY_TYPE, FIND_ANY_QUALITY,
		FIND_ANY_FRAME);
	while (npcs.found()) {
		diner = npcs.current;
		x = Item_getX(npcs.current);
		y = Item_getY(npcs.current);
		dir = GetFacing(&diner);
		if (NPC(&diner)->workType == WORK_EAT_AT_INN &&
				(npcs.current.frame() == 10 || npcs.current.frame() == 26)) {
			FindItemInArea(&served, Coord(x + DirDeltaX[dir]), Coord(y + DirDeltaY[dir]),
				Coord(x + DirDeltaX[dir]), Coord(y + DirDeltaY[dir]), 0, serving.type(), FIND_ANY_QUALITY, frame);
			if (!served.found()) {
				if (type == TYPE_PLATE && CanWalkAt(Coord(x + DirDeltaX[dir]), Coord(y + DirDeltaY[dir]),
						Item_getZ(&diner) + 2, type) ||
					type == TYPE_FOOD && CanWalkAt(Coord(x + DirDeltaX[dir]), Coord(y + DirDeltaY[dir]),
						Item_getZ(&diner) + 3, TYPE_FOOD)) {
					if (CanWalkAt(Coord(x + DirDeltaX[(dir + 6) & 7]), Coord(y + DirDeltaY[(dir + 6) & 7]),
							Item_getZ(npc), Item_typeFrame(*npc)))
						return NPCRef(npcs.current);
					if (CanWalkAt(Coord(x + DirDeltaX[(dir + 10) & 7]), Coord(y + DirDeltaY[(dir + 10) & 7]),
							Item_getZ(npc), Item_typeFrame(*npc)))
						return NPCRef(npcs.current);
				}
			}
		}
		FindItem(&npcs);
	}
	return NPCRef(npcs.current);
}

/*
 * Walk to the cell to the left or right of target as it faces dir, or with dir 8 to any free side.
 * Returns what StartPath does, 0 also when already beside it and 2 when no cell is free.
 */
int8_t WalkBesideItem(objref *npc, objref *target, uint8_t dir)
{
	int8_t result;
	Coord x, y;
	int16_t i;

	x = Item_getX(*target);
	y = Item_getY(*target);
	if (Item_greatestDeltaToItem(*npc, *target) == 1 && (Item_getX(*npc) == x || Item_getY(*npc) == y)) {
		uint8_t toward;

		if (Item_getX(*npc) == x)
			toward = Item_getY(*npc) > y ? 0 : 4;
		else
			toward = Item_getX(*npc) > x ? 6 : 2;
		if (dir == 8) {
			NPC(npc)->direction = toward;
			return 0;
		}
		/* at a diner's left or right hand; from behind he still has to walk round */
		if (toward == ((dir + 2) & 7) || toward == ((dir + 6) & 7)) {
			NPC(npc)->scheduleValue = toward == ((dir + 6) & 7);
			NPC(npc)->direction = dir;
			return 0;
		}
	}
	if (dir == 8) {
		for (i = 2; i < 10; i += 2) {
			if (CanWalkAt(x + DirDeltaX[i & 7], y + DirDeltaY[i & 7], Item_getZ(npc), Item_typeFrame(*npc))) {
				x += DirDeltaX[i & 7];
				y += DirDeltaY[i & 7];
				dir = (i + 4) & 7;
				break;
			}
		}
		if (i == 10)
			return 2;
	} else {
		if (CanWalkAt(x + DirDeltaX[(dir + 6) & 7], y + DirDeltaY[(dir + 6) & 7],
				Item_getZ(npc), Item_typeFrame(*npc))) {
			NPC(npc)->scheduleValue = 0;
			x += DirDeltaX[(dir + 6) & 7];
			y += DirDeltaY[(dir + 6) & 7];
		} else if (CanWalkAt(x + DirDeltaX[(dir + 2) & 7], y + DirDeltaY[(dir + 2) & 7],
				Item_getZ(npc), Item_typeFrame(*npc))) {
			NPC(npc)->scheduleValue = 1;
			x += DirDeltaX[(dir + 2) & 7];
			y += DirDeltaY[(dir + 2) & 7];
		} else
			return 2;
	}
	result = StartPath(*npc, x, y, 0, 100, DiscardedPathLength, 0);
	if (result == 0)
		NPC(npc)->direction = dir;
	return result;
}

/* Set a new serving on the table ahead of the diner beside the waiter, unless one is there. */
void SetDownServing(objref *npc, TypeFrame &serving)
{
	Coord x, y;
	objref dish;
	int16_t dropX, dropY, dropZ, ownX, ownY, ownZ;
	AreaSearch existing;
	int16_t frame;

	if (serving.type() == TYPE_PLATE)
		frame = PlateFrames[GenerateRandomIntegerInRange(2)];
	else if (serving.type() == TYPE_FOOD)
		frame = FoodFrame(GenerateRandomIntegerInRange(17));
	else if (serving.flipped())
		frame = serving.frame();
	else
		frame = FIND_ANY_FRAME;
	x = Item_getX(*npc);
	y = Item_getY(*npc);
	x += DirDeltaX[(GetFacing(npc) + (NPC(npc)->scheduleValue ? 7 : 1)) & 7];
	y += DirDeltaY[(GetFacing(npc) + (NPC(npc)->scheduleValue ? 7 : 1)) & 7];
	FindItemInArea(&existing, x, y, x, y, 0, serving.type(), FIND_ANY_QUALITY, FIND_ANY_FRAME);
	if (existing.found())
		return;
	/* nothing reads these */
	dropX = x;
	dropY = y;
	dropZ = Item_getZ(npc) + (serving.type() == TYPE_PLATE ? 0 : 1) + 2;
	ownX = Item_getX(*npc);
	ownY = Item_getY(*npc);
	ownZ = Item_getZ(npc);
	/* a plate sits on the table top, food on the plate */
	if (CanWalkAt(x, y, Item_getZ(npc) + (serving.type() == TYPE_PLATE ? 0 : 1) + 2, serving.type())) {
		CreateItem(&dish, serving.type(), x, y, Item_getZ(npc) + (serving.type() == TYPE_PLATE ? 0 : 1) + 2);
		Item_setTemporary(&dish);
		Item_clearOkayToTake(&dish);
		if (frame != FIND_ANY_FRAME)
			Item_setFrame(&dish, ClampShapeFrame(dish.type(), frame));
	}
}

/* An item of this kind within 25 cells with no one beside it but the waiter and a free side to reach. */
objref FindItemToClear(objref *npc, TypeFrame &wanted)
{
	int16_t frame;
	Coord x, y;
	AreaSearch items;
	AreaSearch beside;
	int16_t dir;

	if (wanted.flipped())
		frame = wanted.frame();
	else
		frame = FIND_ANY_FRAME;
	FindItemInArea(&items, Coord(Item_getX(*npc) - 25), Coord(Item_getY(*npc) - 25),
		Coord(Item_getX(*npc) + 25), Coord(Item_getY(*npc) + 25), 0, wanted.type(), FIND_ANY_QUALITY, frame);
	while (items.found()) {
		x = Item_getX(items.current);
		y = Item_getY(items.current);
		for (dir = 0; dir < 8; dir += 2) {
			FindItemInArea(&beside, x + DirDeltaX[dir], y + DirDeltaY[dir],
				x + DirDeltaX[dir], y + DirDeltaY[dir], FIND_NPC, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			if (npc->off == beside.current.off)
				FindItem(&beside);
			if (beside.found())
				break;
		}
		if (dir == 8) {
			for (dir = 0; dir < 8; dir += 2)
				if (CanWalkAt(Coord(x + DirDeltaX[dir]), Coord(y + DirDeltaY[dir]),
						Item_getZ(npc), Item_typeFrame(*npc)))
					return objref(items.current.off);
		}
		FindItem(&items);
	}
	return objref(items.current.off);
}

/* Take away an item of this kind from the cell the waiter faces. */
void RemoveItemAhead(objref *npc, TypeFrame &wanted)
{
	AreaSearch ahead;
	int16_t frame;

	if (wanted.flipped())
		frame = wanted.frame();
	else
		frame = FIND_ANY_FRAME;
	FindItemInArea(&ahead, Coord(Item_getX(*npc) + DirDeltaX[GetFacing(npc)]),
		Coord(Item_getY(*npc) + DirDeltaY[GetFacing(npc)]),
		Coord(Item_getX(*npc) + DirDeltaX[GetFacing(npc)]),
		Coord(Item_getY(*npc) + DirDeltaY[GetFacing(npc)]), 0, wanted.type(), FIND_ANY_QUALITY, frame);
	if (ahead.found())
		Item_delete(&objref(ahead.current.off));
}
