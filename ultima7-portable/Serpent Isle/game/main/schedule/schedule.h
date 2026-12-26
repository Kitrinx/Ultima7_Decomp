#ifndef SCHEDULE_H
#define SCHEDULE_H

struct NPCRef;
struct objref;

/* What an NPC does for each activity, in the order of WorkTypeHandlers; the waiter's is in scheserv.h. */
void RunPaceSchedule(struct objref *npc);
void RunTalkSchedule(struct objref *npc);
void RunDanceSchedule(struct objref *npc);
void RunEatSchedule(struct objref *npc);
void RunFarmSchedule(struct objref *npc);
void RunTendShopSchedule(struct NPCRef *npc);
void RunMinerSchedule(struct objref *npc);
void DoWorkHound(struct objref *npc);
void RunStandSchedule(struct objref *npc);
void RunLoiterSchedule(struct NPCRef *npc);
void RunWanderSchedule(struct NPCRef *npc);
void RunBlacksmithSchedule(struct objref *npc);
void RunSleepSchedule(struct objref *npc);
void RunMajorSitSchedule(struct objref *npc);
void RunGrazeSchedule(struct objref *npc);
void RunBakeSchedule(struct objref *npc);
void RunSewSchedule(struct objref *npc);
void RunShySchedule(struct objref *npc);
void RunLabSchedule(struct objref *npc);
void RunThiefSchedule(struct objref *npc);
void RunPathfindSchedule(struct objref *npc);
void RunKidGamesSchedule(struct objref *npc);
void RunEatAtInnSchedule(struct objref *npc);
void RunDuelSchedule(struct objref *npc);
void RunPreachSchedule(struct objref *npc);
void RunPatrolSchedule(struct objref *npc);
void RunDeskWorkSchedule(struct objref *npc);
void DoWorkSit(struct objref *npc);
void DoWorkFillBucket(struct objref *npc);
void DoWorkRead(struct objref *npc);
void DoWorkPayRespects(struct objref *npc);
void DoWorkFillWaterTrough(struct objref *npc);
void DoWorkArchery(struct objref *npc);
void DoWorkFencing(struct objref *npc);
void DoWorkReadyHand(struct objref *npc);
void DoWorkCheckLight(struct objref *npc);
void DoWorkTag(struct objref *npc);
void DoWorkCheckShutters(struct objref *npc);
void DoWorkCheckArea(struct objref *npc);

#ifdef __cplusplus
extern "C" {
#endif
void RunWaitSchedule(void);
#ifdef __cplusplus
}
#endif

void ResumeWaitingPatrols();

#endif
