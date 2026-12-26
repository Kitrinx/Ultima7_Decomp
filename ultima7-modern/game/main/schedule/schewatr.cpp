/* Serpent Isle SI.EXE, overlay segment 290 (file offsets 0x07d570 to 0x07d8ed, 893 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "u7npc.h"
#include "item.h"
#include "coord.h"
#include "actitem.h"
#include "search.h"
#include "actutil.h"
#include "script.h"
#include "rules.h"
#include "typelist.h"
#include "schedule.h"

/* Fill the water trough: carry buckets from the well and pour them in until it shows full (frame 3). */
void DoWorkFillWaterTrough(objref *npc)
{
	objref bucket;
	AreaSearch trough;

	switch (CUR_SCHED(npc).state) {
	case 0:
		FindNearestItem(&trough, Item_getX(*npc), Item_getY(*npc), 25, 0, TYPE_WATER_TROUGH_NS, FIND_ANY_QUALITY,
			FIND_ANY_FRAME);
		if (trough.found() && trough.current.frame() == 3)
			Npc_popSchedule(npc, 0);
		else
			CUR_SCHED(npc).state++;
		break;
	case 1:
		Npc_pushSchedule(npc, WORK_FILL_BUCKET, TYPE_WELL, -1, 0);
		break;
	case 2:
		if (IsBlocked(npc))
			Npc_popSchedule(npc, -1);
		else
			Npc_pushSchedule(npc, WORK_GOTO_ITEM, TYPE_WATER_TROUGH_NS, -1, 0);
		break;
	case 3:
		if (IsBlocked(npc))
			Npc_popSchedule(npc, -1);
		else {
			PostScheduleScript(npc, MakeScript(SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2, SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2,
				SCRIPT_END));
			FindNearestItem(&trough, Item_getX(*npc), Item_getY(*npc), 5, 0, TYPE_WATER_TROUGH_NS, FIND_ANY_QUALITY,
				FIND_ANY_FRAME);
			PostScriptToItem(&trough.current, MakeScript(SCRIPT_WAIT, 4,
				SCRIPT_SFX, SoundNumber(SFX_SPLASH), SCRIPT_NEXT_FRAME_MAX, SCRIPT_END));
		}
		break;
	case 4:
		bucket = FindCarriedItem(npc, TYPE_BUCKET);
		if (bucket.valid())
			Item_setFrame(&bucket, 0);
		PostScheduleScript(npc, MakeScript(SCRIPT_BEND_FRAME, SCRIPT_WAIT, 2, SCRIPT_STAND_FRAME, SCRIPT_WAIT, 2,
			SCRIPT_END));
		FindNearestItem(&trough, Item_getX(*npc), Item_getY(*npc), 5, 0, TYPE_WATER_TROUGH_NS, FIND_ANY_QUALITY,
			FIND_ANY_FRAME);
		if (trough.current.frame() < 3)
			CUR_SCHED(npc).state = 1;
		break;
	case 5:
		Npc_pushSchedule(npc, WORK_DROP_ITEM, TYPE_BUCKET, -1, 0);
		break;
	case 6:
		Npc_popSchedule(npc, 0);
		break;
	}
}
