#ifndef U7NPC_H
#define U7NPC_H

#include "activity.h"
#include "typefram.h"

#include "datanode.h"

struct NpcSaver : DataNode {
	int unused;
	char *name();
	void load(char *dir);
	void save(char *dir);
	void refresh(char *dir);
};

#define NPC_COUNT                  356
#define FIRST_MONSTER_NUMBER       256

/* Alignments. Good, evil and chaotic are hostile to each other, neutral to none. */
#define ALIGNMENT_NEUTRAL          0
#define ALIGNMENT_GOOD             1
#define ALIGNMENT_EVIL             2
#define ALIGNMENT_CHAOTIC          3

/* NPC status bits. */
#define NPC_FACING_MASK            0x07
#define NPC_ALIGNMENT_MASK         0x18
#define NPC_INITIAL_ALIGNMENT_MASK 0x60
#define NPC_ASLEEP                 0x80
#define NPC_CHARMED                0x100
#define NPC_CURSED                 0x200
#define NPC_HURT_BY_CONTACT        0x400    /* this step */
#define NPC_IN_PARTY               0x800
#define NPC_PARALYZED              0x1000
#define NPC_POISONED               0x2000
#define NPC_PROTECTED              0x4000
#define NPC_DEAD                   0x8000

/* In typeFlags. */
#define NPC_ARRIVAL_RADIUS_MASK    0x07    /* how near its combat spot counts as there */
#define NPC_HIT_FLASH              0x08
#define NPC_FLY                    0x10
#define NPC_WALK                   0x20
#define NPC_SWIM                   0x40
#define NPC_ETHEREAL               0x80

/* In typeFlagsHigh. */
#define NPC_WANTS_PRIMARY          0x01    /* fights its primary target, not its secondary */
#define NPC_MALE                   0x02
#define NPC_BLEEDING               0x04
#define NPC_PATH_STOPPED           0x08
#define NPC_MIGHT                  0x10    /* doubles a statistic and lifts a weak one to 10 */
#define NPC_IN_ACTION              0x20
#define NPC_CONJURED               0x40
#define NPC_SUMMONED               0x80

struct objref;
struct NPCRef;
struct Loc;
struct CellCoord;
struct far TypeFrame;

/* One slot of an NPC's schedule stack; bytes 2-6 belong to the running schedule. */
struct ScheduleSlot {
	unsigned char kind, state;
	int x, y;
	unsigned char counter;
};

/* The 105-byte NPC buffer record: NPC.DAT record bytes 12 onward. */
struct far NpcBuffer {
	int nextFree;
	int ref;
	unsigned status;
	unsigned char strength, dexterity, intelligence, combat;
	unsigned char workType, defaultAttackMode;
	unsigned type;
	unsigned char hitPoints;
	unsigned char magic, mana, face;
	unsigned char scheduleC;
	char unusedByte;
	long experience;
	unsigned char training;
	int primaryTarget, secondaryTarget, oppressor;
	int iVr[2], sVr[2];
	unsigned char typeFlags, typeFlagsHigh;
	char direction;
	unsigned schedulePosition;
	int scheduleFlags;
	ScheduleSlot schedules[5];
	unsigned char food;
	unsigned char currentSchedule;
	int result;
	unsigned scheduleValue, scheduleToggle;
	char name[16];
	void changeFlags(unsigned clear, unsigned set) {
		status &= ~clear;
		status |= set;
	}
	/* Alignment lives in status bits 3-4. */
	void setAlignment(unsigned char n) {
		status &= ~NPC_ALIGNMENT_MASK;
		status |= (n << 3) & NPC_ALIGNMENT_MASK;
	}
	void setInitialAlignment(unsigned char n) {
		status &= ~NPC_INITIAL_ALIGNMENT_MASK;
		status |= (n << 5) & NPC_INITIAL_ALIGNMENT_MASK;
	}
	void setType(TypeFrame value) { type = value.bits; }
	/* Status bits 0-2 hold the facing. */
	unsigned char facing() { return status & NPC_FACING_MASK; }
	unsigned char hasStatus(unsigned mask) { return (status & mask) != 0; }
	unsigned char moving(unsigned char mask) { return typeFlags & mask; }
	unsigned char marked(unsigned char mask) { return typeFlagsHigh & mask; }
};

/* Where the NPC buffers sit in the memory manager. */
struct NpcBufferPool {
	long address;
	NpcBufferPool() { address = 0; }
};

extern int FreeNpcNumbers;
extern int FreeMonsterNumbers;
extern NpcBufferPool NpcPool;

void far Npc_setSchedule(objref *who, char activity);
void far Npc_pushSchedule(objref *who, char activity, int x, int y, char counter);
void far Npc_popSchedule(objref *who, int result);
void far ResetNpcSchedules(void);

NpcBuffer far *far GetNpcBufferForIbo(objref *ref);
#define NPC(p) GetNpcBufferForIbo(p)
#define CUR_SCHED(p) (NPC(p)->schedules[NPC(p)->currentSchedule])
unsigned char far Npc_getStrength(objref *ref);
unsigned char far Npc_getDexterity(objref *ref);
unsigned char far Npc_getIntelligence(objref *ref);
unsigned char far Npc_getCombat(objref *ref);
int far Npc_getLevel(objref *ref);
unsigned char far Item_isAvatar(objref *ref);
unsigned char far CreateNpc(objref *ref, TypeFrame far &shape, CellCoord x, CellCoord y, int z);
void far GetNpcIbo(objref *ref, int number);
int far Item_getNpcNumber(objref *ref);
unsigned char far Npc_hasItemTarget(objref *ref);
int far Npc_getItemTarget(objref *ref);
void far Npc_getTargetCoords(objref *ref, int *x, int *y, int *z);
void far Npc_setItemTarget(objref *ref, int target);
void far Npc_setCoordTarget(objref *ref, int *x, int *y, int z);
void far Npc_setTargetWeapon(objref *ref, unsigned value);
void far Npc_setMale(objref *ref);
void far Npc_setFemale(objref *ref);
unsigned char far Npc_isMale(objref *ref);
unsigned char far IsNpcUnconscious(objref *ref);

unsigned char FindAvatarNpc(void);
void Npc_clearTargets(objref *who);

void Npc_runSchedule(objref *who);

/* The NPC's last path failed or was stopped. */
inline char IsBlocked(objref *who)
{
	return GetNpcBufferForIbo(who)->result == -1 || GetNpcBufferForIbo(who)->marked(NPC_PATH_STOPPED);
}

/* Accessors for an NPC's buffer record. */
inline unsigned char IsInParty(objref *who) { return (GetNpcBufferForIbo(who)->status & NPC_IN_PARTY) != 0; }
inline unsigned char IsDead(objref *who) { return (GetNpcBufferForIbo(who)->status & NPC_DEAD) != 0; }
inline unsigned char IsAsleep(objref *who) { return (GetNpcBufferForIbo(who)->status & NPC_ASLEEP) != 0; }
inline unsigned char IsParalyzed(objref *who) { return (GetNpcBufferForIbo(who)->status & NPC_PARALYZED) != 0; }
inline unsigned char HasOppressor(objref *who) { return GetNpcBufferForIbo(who)->oppressor != -1; }
inline unsigned char GetAlignment(objref *who) { return (GetNpcBufferForIbo(who)->status & NPC_ALIGNMENT_MASK) >> 3; }
inline unsigned char GetFacing(objref *who) { return GetNpcBufferForIbo(who)->status & NPC_FACING_MASK; }
inline unsigned char HasTarget(objref *who) { return GetNpcBufferForIbo(who)->primaryTarget != -1; }
inline unsigned char HasSecondary(objref *who) { return GetNpcBufferForIbo(who)->secondaryTarget != -1; }
inline unsigned char WantsPrimary(objref *who) { return GetNpcBufferForIbo(who)->typeFlagsHigh & NPC_WANTS_PRIMARY; }
inline unsigned char HasStatus(objref *who, unsigned mask) { return (GetNpcBufferForIbo(who)->status & mask) != 0; }
inline void ChangeStatus(objref *who, unsigned clear, unsigned set)
{
	NpcBuffer far *npc = GetNpcBufferForIbo(who);
	npc->status &= ~clear;
	npc->status |= set;
}
inline unsigned char IsOnOutermostSchedule(objref *who) { return GetNpcBufferForIbo(who)->currentSchedule == 0; }
inline unsigned char IsInCombat(objref *who)
{
	return GetNpcBufferForIbo(who)->workType == WORK_COMBAT && IsOnOutermostSchedule(who);
}

/* Food 10 and up is fed, 5 to 9 hungry, 1 to 4 starving and 0 famished. */
inline unsigned char IsWellFed(objref *who) { return GetNpcBufferForIbo(who)->food >= 10; }
inline unsigned char IsHungry(objref *who)
{
	return GetNpcBufferForIbo(who)->food < 10 && GetNpcBufferForIbo(who)->food >= 5;
}
inline unsigned char IsStarving(objref *who)
{
	return GetNpcBufferForIbo(who)->food < 5 && GetNpcBufferForIbo(who)->food > 0;
}
inline unsigned char IsFamished(objref *who) { return GetNpcBufferForIbo(who)->food == 0; }

void far DetachItem(int item);
void far SendNPCToLunch(NPCRef npc);

extern char *U7NBufFileName;
extern NpcSaver NpcBufferFile;

int far Npc_getScheduleVariable0(objref *ref);
int far Npc_getScheduleVariable1(objref *ref);

#endif
