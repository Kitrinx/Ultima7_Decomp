#ifndef SCHEDULE_H
#define SCHEDULE_H

struct NPCRef;
struct objref;

/* What an NPC does for each activity, in the order of WorkTypeHandlers; the waiter's is in scheserv.h. */
void far RunPaceSchedule(struct objref *npc);
void far RunTalkSchedule(struct objref *npc);
void far RunDanceSchedule(struct objref *npc);
void far RunEatSchedule(struct objref *npc);
void far RunFarmSchedule(struct objref *npc);
void far RunTendShopSchedule(struct NPCRef *npc);
void far RunMinerSchedule(struct objref *npc);
void far DoWorkHound(struct objref *npc);
void far RunStandSchedule(struct objref *npc);
void far RunLoiterSchedule(struct NPCRef *npc);
void far RunWanderSchedule(struct NPCRef *npc);
void far RunBlacksmithSchedule(struct objref *npc);
void far RunSleepSchedule(struct objref *npc);
void far RunMajorSitSchedule(struct objref *npc);
void far RunGrazeSchedule(struct objref *npc);
void far RunBakeSchedule(struct objref *npc);
void far RunSewSchedule(struct objref *npc);
void far RunShySchedule(struct objref *npc);
void far RunLabSchedule(struct objref *npc);
void far RunThiefSchedule(struct objref *npc);
void far RunPathfindSchedule(struct objref *npc);
void far RunKidGamesSchedule(struct objref *npc);
void far RunEatAtInnSchedule(struct objref *npc);
void far RunDuelSchedule(struct objref *npc);
void far RunPreachSchedule(struct objref *npc);
void far RunPatrolSchedule(struct objref *npc);
void far RunDeskWorkSchedule(struct objref *npc);
void far DoWorkSit(struct objref *npc);
void far DoWorkFillBucket(struct objref *npc);
void far DoWorkRead(struct objref *npc);
void far DoWorkPayRespects(struct objref *npc);
void far DoWorkFillWaterTrough(struct objref *npc);
void far DoWorkArchery(struct objref *npc);
void far DoWorkFencing(struct objref *npc);
void far DoWorkReadyHand(struct objref *npc);
void far DoWorkCheckLight(struct objref *npc);
void far DoWorkTag(struct objref *npc);
void far DoWorkCheckShutters(struct objref *npc);
void far DoWorkCheckArea(struct objref *npc);

#ifdef __cplusplus
extern "C" {
#endif
void RunWaitSchedule(void);
#ifdef __cplusplus
}
#endif

void far ResumeWaitingPatrols();

#endif
