/* Black Gate U7.EXE, overlay segment 284 (file offsets 0x085260 to 0x08561e, 958 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "u7port.h"
#include "activity.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "random.h"
#include "actitem.h"
#include "search.h"
#include "script.h"
#include "typelist.h"
#include "schedule.h"

/* Lab work: stir at the cauldron and now and then carry a potion to a table. */
void RunLabSchedule(objref *npc)
{
	AreaSearch cauldron;

	switch (CUR_SCHED(npc).state) {
	case 0:
		Npc_pushSchedule(npc, WORK_GOTO_SCH_D, -1, -1);
		break;
	case 1:
		Npc_pushSchedule(npc, WORK_READ, -1, -1);
		break;
	case 2:
		if (RollChance(3))
			Npc_pushSchedule(npc, WORK_CHECK_AREA, 1, -1);
		else
			CUR_SCHED(npc).state++;
		break;
	case 3:
		Npc_pushSchedule(npc, WORK_GRAB_ITEM, MakeTypeFrame(TYPE_POTION, RollRandom(8)), 1);
		break;
	case 4:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else
			Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_CAULDRON, -1);
		break;
	case 5:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else {
			PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2, SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_END));
			if (RollChance(2)) {
				FindNearestItem(&cauldron, Item_getX(*npc), Item_getY(*npc), 1, 0, TYPE_CAULDRON, FIND_ANY_QUALITY,
					FIND_ANY_FRAME);
				if (cauldron.found()) {
					/* Borland evaluated arguments right to left. */
					int16_t wait = GenerateRandomIntegerInRange(91) + 40;
					PostScriptToItem(&cauldron.current, MakeScript(SCRIPT_WAIT, 6,
						SCRIPT_FRAME, GenerateRandomIntegerInRange(4) + 1,
						SCRIPT_WAIT, wait, SCRIPT_FRAME, 0, SCRIPT_END));
				}
			}
		}
		break;
	case 6:
		PostScheduleScript(npc, MakeScript(SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
			SCRIPT_END));
		break;
	case 7:
		Npc_pushSchedule(npc, WORK_DROP_ITEM, TYPE_POTION, RollRandom(2) ? TYPE_TABLE_4x2x2 : TYPE_TABLE_2x4x2);
		break;
	case 8:
		if (RollChance(4))
			CUR_SCHED(npc).state = 1;
		else
			CUR_SCHED(npc).state = 2;
		break;
	}
}
