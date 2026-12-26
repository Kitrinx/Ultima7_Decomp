/* Serpent Isle SI.EXE, overlay segment 296 (file offsets 0x07fae0 to 0x080438, 2392 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "u7npc.h"
#include "item.h"
#include "coord.h"
#include "gtimer.h"
#include "sprite.h"
#include "npcpath.h"
#include "random.h"
#include "script.h"
#include "actitem.h"
#include "usehook.h"
#include "search.h"
#include "text.h"
#include "movepath.h"
#include "rules.h"
#include "typelist.h"
#include "schedule.h"

/*
 * Walk to the nearest shutters in the wrong state for the hour and use them: open by day, closed by
 * night. With an argument of 1, walk back afterwards. Parrots skip the chore.
 */
void DoWorkCheckShutters(objref *npc)
{
	Coord x, y;
	int16_t type, otherType;
	int16_t workType;
	int16_t facing;
	int16_t frame;
	objref shutters;
	AreaSearch first, second, nearby, next;
	int16_t radius;

	switch (CUR_SCHED(npc).state) {
	case 0:
		if (npc->type() == TYPE_PARROT) {
			CUR_SCHED(npc).state = 4;
			break;
		}
		/* an argument of 1 asks to come back here afterwards */
		if (CUR_SCHED(npc).x == 1) {
			CUR_SCHED(npc).x = Item_getX(*npc);
			CUR_SCHED(npc).y = Item_getY(*npc);
		}
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		type = TYPE_CLOSED_SHUTTER_NS;
		otherType = TYPE_CLOSED_SHUTTER_EW;
		/* frames 0-3 are closed shutters and 4-7 open ones */
		if (IsDaytime())
			frame = 3;
		else
			frame = 7;
		if (!ShuttersOpenByFrame()) {
			if (!IsDaytime()) {
				type = TYPE_OPEN_SHUTTER_EW;
				otherType = TYPE_OPEN_SHUTTER_NS;
			}
			frame = 0xff;
		}
		workType = NPC(npc)->workType;
		switch (workType) {
		case WORK_PREACH:
			radius = 12;
			break;
		case WORK_SLEEP:
		case WORK_WAITER:
			radius = 10;
			break;
		default:
			radius = 15;
		}
		/* the nearest shutters of each type in any of the four frames */
		FindNearestItem(&first, x, y, radius, 0, type, FIND_ANY_QUALITY, frame);
		int8_t f;
		for (f = frame - 1; ShuttersOpenByFrame() && f >= (int8_t) frame - 3; f--) {
			FindNearestItem(&next, x, y, radius, 0, type, FIND_ANY_QUALITY, f);
			if (!first.found() && next.found())
				first = next;
			else if (first.found() && next.found()
				&& Item_greatestDeltaToItem(*npc, next.current) < Item_greatestDeltaToItem(*npc, first.current))
				first = next;
		}
		FindNearestItem(&second, x, y, radius, 0, otherType, FIND_ANY_QUALITY, frame);
		for (f = frame - 1; ShuttersOpenByFrame() && f >= (int8_t) frame - 3; f--) {
			FindNearestItem(&next, x, y, radius, 0, otherType, FIND_ANY_QUALITY, f);
			if (!second.found() && next.found())
				second = next;
			else if (second.found() && next.found()
				&& Item_greatestDeltaToItem(*npc, next.current) < Item_greatestDeltaToItem(*npc, second.current))
				second = next;
		}
		if (first.found() && !second.found())
			shutters = objref(first);
		else if (!first.found() && second.found())
			shutters = objref(second);
		else if (!first.found() && !second.found()) {
			Npc_popSchedule(npc, -1);
			break;
		} else {
			if (Item_greatestDeltaToItem(*npc, first.current) < Item_greatestDeltaToItem(*npc, second.current))
				shutters = objref(first);
			else
				shutters = objref(second);
		}
		if (ShuttersOpenByFrame()) {
			CUR_SCHED(npc).counter = shutters.frame();
			Npc_pushSchedule(npc, WORK_GOTO_ITEM, MakeTypeFrame(shutters.type(), shutters.frame()), -1, 0);
		} else
			Npc_pushSchedule(npc, WORK_GOTO_ITEM, shutters.type(), -1, 0);
		break;
	case 1:
		if (IsBlocked(npc))
			Npc_popSchedule(npc, -1);
		else
			PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 1, SCRIPT_READY_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_END));
		break;
	case 2:
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		facing = NPC(npc)->facing();
		/* the type the walk ended at is in result, the frame of the shutters picked in counter */
		frame = ShuttersOpenByFrame() ? CUR_SCHED(npc).counter : 0xff;
		FindNearestItem(&nearby, x, y, 3, 0, NPC(npc)->result, FIND_ANY_QUALITY, frame);
		if (nearby.found()) {
			/* "These should be closed." and two more at night, else "Ah, 'tis better!" and two more */
			if (!IsDaytime())
				SpriteManager_barkOnItem(&gSpriteManager, *npc,
					GetGameText(1, GenerateRandomIntegerInRange(3) + 113), 0, 15, 0);
			else
				SpriteManager_barkOnItem(&gSpriteManager, *npc,
					GetGameText(1, GenerateRandomIntegerInRange(3) + 116), 0, 15, 0);
			RunUsable(1, nearby.current, -1);
		}
		PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 15, SCRIPT_END));
		if (CUR_SCHED(npc).x == -1)
			Npc_popSchedule(npc, nearby.found() ? 0 : -1);
		else {
			if (StartPath(*npc, CUR_SCHED(npc).x, CUR_SCHED(npc).y, 0, 100, DiscardedPathLength, 0) == 0)
				CUR_SCHED(npc).x = nearby.found();
			else
				Npc_popSchedule(npc, -1);
		}
		break;
	case 3:
		ContinueScheduleWalk(npc);
		break;
	case 4:
		Npc_popSchedule(npc, CUR_SCHED(npc).x ? 0 : -1);
		break;
	}
}
