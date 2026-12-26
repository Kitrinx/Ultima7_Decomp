/* Serpent Isle SI.EXE, overlay segment 344 (file offsets 0x0a1ff0 to 0x0a23f7, 1031 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "activity.h"
#include "item.h"
#include "u7npc.h"
#include "gtimer.h"
#include "crime.h"
#include "sche.h"
#include "sche_ov1.h"
#include "coord.h"
#include "cheat.h"
#include "actitem.h"
#include "actutil.h"
#include "attack.h"
#include "mapview.h"
#include "npcref.h"
#include "camera.h"
#include "rules.h"
#include "appts.h"
#define NPC_FLAG(p, mask) ((uint8_t) ((NPC(p)->status & (mask)) != 0))
#define DEAD(p) ((uint8_t) (Item_getHitPoints(p) <= 0))
#define IS_KIND(p, expected) ((int8_t) (GetItemZAndStuff(p).kind() == (expected)))

void UpdateNpcSchedules(void)
{
	objref npc;
	uint8_t workType;
	Coord x, y;
	uint8_t busy;
	int16_t npcNum;

	SchedulePeriod = GameTime.getHour() / 3;
	for (npcNum = 0; npcNum < FIRST_MONSTER_NUMBER; npcNum++) {
		if (DoScheduleNpc != -1 && DoScheduleNpc != npcNum)
			continue;
		GetNpcIbo(&npc, npcNum);
		/* skip party members, the paralyzed, the dead and the asleep */
		if (npc.valid() && !NPC_FLAG(&npc, NPC_IN_PARTY)
			&& !NPC_FLAG(&npc, NPC_PARALYZED) && !DEAD(&npc)
			&& !NPC_FLAG(&npc, NPC_DEAD)
			&& (!NPC_FLAG(&npc, NPC_ASLEEP) || NPC(&npc)->workType == WORK_SLEEP)
			&& NPC(&npc)->workType != WORK_WAIT
			&& (NPC(&npc)->workType != WORK_SPECIAL || !HasPathfindSchedule())) {
			busy = IS_KIND(&npc, LOCATION_OFF_MAP) ? 0 : (int16_t) IsItemInCellWindow(npc);
			if (NPC(&npc)->workType != WORK_COMBAT || !busy) {
				workType = Schedule_getWorkType(&ScheduleTable,
					Item_getNpcNumber(&npc), SchedulePeriod);
				if (workType == WORK_NONE)
					continue;
				Schedule_getCoord(&ScheduleTable, Item_getNpcNumber(&npc),
					SchedulePeriod, &x, &y);
				if (NPC(&npc)->workType == workType &&
					(GetDistance(Item_getX(npc), Item_getY(npc),
					GetItemZAndStuff(&npc).z(), x, y, 0) <= 25
					|| NPC(&npc)->workType == WORK_PATROL))
					continue;
				if (NPC(&npc)->workType == WORK_SLEEP)
					WakeUpNpc(&npc);
				Npc_setSchedule(&npc, workType);
				if (!busy) {
					if (IsOutOfSight(Item_getX(AvatarRef),
						Item_getY(AvatarRef), GetItemZAndStuff(&AvatarRef).z(), x, y, 0, 24)) {
						Item_move(&npc, x, y, 0);
					} else if (!PlaceNpcNearAvatar(&npc, x, y, 1)) {
						Npc_setSchedule(&npc, WORK_WANDER);
						CUR_SCHED(&npc).state = 1;
					}
				}
			}
		}
	}
}
