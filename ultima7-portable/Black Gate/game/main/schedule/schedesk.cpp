/* Black Gate U7.EXE, overlay segment 295 (file offsets 0x08b680 to 0x08ba34, 948 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "u7port.h"
#include "activity.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "actutil.h"
#include "random.h"
#include "actitem.h"
#include "search.h"
#include "script.h"
#include "typelist.h"
#include "schedule.h"

/* Desk work: sit at the nearer desk, or take a new desk item to one of the tables in reach. */
void RunDeskWorkSchedule(objref *npc)
{
	int16_t frame, pick;
	int16_t x, y;
	int16_t item;
	char found[4];
	uint8_t any;
	int16_t i;
	AreaSearch desk1, desk2, place;
	int16_t places[4] = { TYPE_DESK_EW, TYPE_TABLE_3x3x2, TYPE_TABLE_3x2x2, TYPE_DESK_NS };

	switch (CUR_SCHED(npc).state) {
	case 0:
		Npc_pushSchedule(npc, WORK_GOTO_SCH_D, -1, -1);
		break;
	case 1: {
		ScheduleSlot &slot = CUR_SCHED(npc);    /* Borland found the slot before rolling. */
		slot.state = (GenerateRandomIntegerInRange(3) + 1) * 10;
		break;
	}
	case 10:
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		FindNearestItem(&desk1, x, y, 25, 0, TYPE_DESK_NS, FIND_ANY_QUALITY, FIND_ANY_FRAME);
		FindNearestItem(&desk2, x, y, 25, 0, TYPE_DESK_EW, FIND_ANY_QUALITY, FIND_ANY_FRAME);
		if (Item_greatestDeltaToItem(*npc, desk1.current.off) < Item_greatestDeltaToItem(*npc, desk2.current.off) ||
			!desk2.found())
			Npc_pushSchedule(npc, WORK_SIT, TYPE_DESK_NS, -1);
		else
			Npc_pushSchedule(npc, WORK_SIT, TYPE_DESK_EW, -1);
		break;
	case 11:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else
			PostScheduleScript(npc, MakeScript(SCRIPT_WAIT, GenerateRandomIntegerInRange(31) + 60, SCRIPT_END));
		break;
	case 12:
		CUR_SCHED(npc).state = 1;
		break;
	case 20:
		x = Item_getX(*npc);
		y = Item_getY(*npc);
		for (i = 0, any = 0; i < 4; i++) {
			FindNearestItem(&place, x, y, 25, 0, places[i], FIND_ANY_QUALITY, FIND_ANY_FRAME);
			if (place.found()) {
				found[i] = 1;
				any = 1;
			} else
				found[i] = 0;
		}
		if (!any)
			CUR_SCHED(npc).state = 1;
		else {
			frame = DeskItemFrames[GenerateRandomIntegerInRange(13)];
			item = MakeTypeFrame(TYPE_DESK_ITEM, frame);
			do
				pick = GenerateRandomIntegerInRange(4);
			while (found[pick] == 0);
			Npc_pushSchedule(npc, WORK_MOVE_ITEM, item, places[pick]);
		}
		break;
	case 21:
		CUR_SCHED(npc).state = 1;
		break;
	case 30:
		Npc_pushSchedule(npc, WORK_CHECK_AREA, 1, -1);
		break;
	case 31:
		CUR_SCHED(npc).state = 1;
		break;
	}
}
