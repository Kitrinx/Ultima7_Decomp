/* Serpent Isle SI.EXE, overlay segment 265 (file offsets 0x0712c0 to 0x071c14, 2388 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "item.h"
#include "coord.h"
#include "u7npc.h"
#include "random.h"
#include "actitem.h"
#include "actmove.h"
#include "search.h"
#include "actutil.h"
#include "script.h"
#include "rules.h"
#include "typelist.h"
#include "schedule.h"

/* Blacksmith: heat a sword blank in the firepit, hammer it on the anvil and quench it in the trough. */
void RunBlacksmithSchedule(objref *npc)
{
	objref blank;
	AreaSearch nearby;

	switch (CUR_SCHED(npc).state) {
	case 0:
		Npc_pushSchedule(npc, WORK_GOTO_SCH_D, -1, -1, 0);
		break;
	case 1:
		if (RollChance(3)) {
			CUR_SCHED(npc).state = 0;
			Npc_pushSchedule(npc, WORK_CHECK_AREA, 1, -1, 0);
		} else {
			/* put down whatever the last pass left in hand */
			while (DeleteCarriedItem(npc, TYPE_TONGS))
				;
			while (DeleteCarriedItem(npc, TYPE_HAMMER))
				;
			while (DeleteCarriedItem(npc, TYPE_SWORD_BLANK))
				;
			Npc_pushSchedule(npc, WORK_MOVE_ITEM, MakeTypeFrame(TYPE_SWORD_BLANK, SwordBlankFrame()), TYPE_FIREPIT, 0);
		}
		break;
	case 2:
		Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_BELLOWS, -1, 0);
		break;
	case 3:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else {
			/* work the bellows while the firepit and the blank heat up */
			PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2, SCRIPT_UP_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_UP_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_LOOP, 0, 7, SCRIPT_END));
			FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
				5, 0, TYPE_BELLOWS, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			PostScriptToItem(&nearby.current, MakeScript(SCRIPT_FRAME, 0, SCRIPT_WAIT, 2, SCRIPT_FRAME, 1,
				SCRIPT_WAIT, 2, SCRIPT_SFX, SoundNumber(SFX_BELLOWS), SCRIPT_CONTINUE, SCRIPT_FRAME, 2,
				SCRIPT_WAIT, 2, SCRIPT_FRAME, 1, SCRIPT_WAIT, 2, SCRIPT_FRAME, 0, SCRIPT_WAIT, 2, SCRIPT_LOOP, 0, 7, SCRIPT_END));
			FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
				10, 0, TYPE_FIREPIT, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			PostScriptToItem(&nearby.current, MakeScript(SCRIPT_FINISH, SCRIPT_WAIT, 34, SCRIPT_NEXT_FRAME_MAX,
				SCRIPT_WAIT, 29, SCRIPT_NEXT_FRAME_MAX, SCRIPT_WAIT, 29, SCRIPT_NEXT_FRAME_MAX, SCRIPT_WAIT, 45,
				SCRIPT_PREV_FRAME, SCRIPT_WAIT, 60, SCRIPT_PREV_FRAME, SCRIPT_WAIT, 105, SCRIPT_PREV_FRAME,
				SCRIPT_END));
			FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
				10, 0, TYPE_FIREPIT, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			if (nearby.found())
				FindNearestItem(&nearby, Item_getX(nearby.current), Item_getY(nearby.current),
					10, 0, TYPE_SWORD_BLANK, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			else
				FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
					10, 0, TYPE_SWORD_BLANK, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			PostScriptToItem(&nearby.current, MakeScript(SCRIPT_FINISH, SCRIPT_WAIT, 34, SCRIPT_NEXT_FRAME_MAX,
				SCRIPT_WAIT, 14, SCRIPT_NEXT_FRAME_MAX, SCRIPT_LOOP, -3, 3, SCRIPT_END));
		}
		break;
	case 4:
		Npc_pushSchedule(npc, WORK_READY_HAND, TYPE_TONGS, 1, 0);
		break;
	case 5:
		Npc_pushSchedule(npc, WORK_MOVE_ITEM, TYPE_SWORD_BLANK, TYPE_ANVIL, 0);
		break;
	case 6:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else
			Npc_pushSchedule(npc, WORK_READY_HAND, TYPE_HAMMER, 1, 0);
		break;
	case 7:
		Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_ANVIL, -1, 0);
		break;
	case 8:
		PostScheduleScript(npc, MakeScript(SCRIPT_READY_FRAME, SCRIPT_WAIT, 2, SCRIPT_RAISE1_FRAME, SCRIPT_WAIT, 2,
			SCRIPT_OUT_FRAME, SCRIPT_SFX, SoundNumber(SFX_HAMMER), SCRIPT_WAIT, 2, SCRIPT_READY_FRAME, SCRIPT_WAIT, 2,
			SCRIPT_LOOP, 0, 2, SCRIPT_END));
		FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
			10, 0, TYPE_SWORD_BLANK, FIND_ANY_QUALITY, FIND_ANY_FRAME);
		PostScriptToItem(&nearby.current, MakeScript(SCRIPT_WAIT, 8, SCRIPT_PREV_FRAME_MIN, SCRIPT_LOOP, 0, 2,
			SCRIPT_END));
		break;
	case 9:
		StowHeldItems(npc);
		FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
			25, 0, TYPE_WATER_TROUGH_NS, FIND_ANY_QUALITY, FIND_ANY_FRAME);
		if (nearby.found() && nearby.current.frame() == 0)
			Npc_pushSchedule(npc, WORK_FILL_WATER_TROUGH, -1, -1, 0);
		else
			CUR_SCHED(npc).state++;
		break;
	case 10:
		Npc_pushSchedule(npc, WORK_GRAB_ITEM, TYPE_SWORD_BLANK, -1, 0);
		break;
	case 11:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else
			Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_WATER_TROUGH_NS, -1, 0);
		break;
	case 12:
		if (IsBlocked(npc))
			CUR_SCHED(npc).state = 1;
		else {
			PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2, SCRIPT_UP_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_UP_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_LOOP, 0, 2, SCRIPT_END));
			FindNearestItem(&nearby, Item_getX(*npc), Item_getY(*npc),
				5, 0, TYPE_WATER_TROUGH_NS, FIND_ANY_QUALITY, FIND_ANY_FRAME);
			PostScriptToItem(&nearby.current, MakeScript(SCRIPT_WAIT, 7, SCRIPT_SFX, SoundNumber(SFX_SPLASH),
				SCRIPT_WAIT, 15, SCRIPT_SFX, SoundNumber(SFX_SPLASH), SCRIPT_WAIT, 15, SCRIPT_SFX, SoundNumber(SFX_SPLASH),
				SCRIPT_CONTINUE, SCRIPT_PREV_FRAME_MIN, SCRIPT_END));
		}
		break;
	case 13:
		blank = FindCarriedItem(npc, TYPE_SWORD_BLANK);
		Item_setFrame(&blank, 0);
		CUR_SCHED(npc).state++;
		break;
	case 14:
		Npc_pushSchedule(npc, WORK_MOVE_ITEM, TYPE_HAMMER, TYPE_TABLE_2x4x2, 0);
		break;
	case 15:
		Npc_pushSchedule(npc, WORK_MOVE_ITEM, TYPE_TONGS, TYPE_TABLE_2x4x2, 0);
		break;
	case 16:
		CUR_SCHED(npc).state = 1;
		break;
	}
}
