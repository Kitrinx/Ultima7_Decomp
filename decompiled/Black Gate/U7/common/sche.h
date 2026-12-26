#ifndef SCHE_H
#define SCHE_H

struct Coord;

/* one entry: from time on, the NPC does type at x, y of region */
struct ScheduleEntry {
	unsigned char time:3;
	unsigned char type:5;
	unsigned char x;
	unsigned char y;
	unsigned char region;
};

/* every NPC's schedules: NPC i owns entries index[i] up to index[i + 1] */
struct Schedules {
	unsigned count;
	unsigned far *index;
	ScheduleEntry far *entries;
	Schedules() { index = 0; entries = 0; }
};

extern char *ScheduleFileName;
extern char *ScheduleTempFileName;
extern Schedules ScheduleTable;
unsigned char Schedule_hasEntry(Schedules *s, unsigned char npc, unsigned char n);

unsigned char Schedule_getWorkType(Schedules *s, unsigned char npc, unsigned char time);
unsigned char Schedule_getPlace(Schedules *s, unsigned char npc, unsigned char time, unsigned char *x,
	unsigned char *y, unsigned char *region);
unsigned char Schedule_getCoord(Schedules *s, unsigned char npc, unsigned char time, Coord *x, Coord *y);
unsigned char Schedule_findEntry(Schedules *s, unsigned char npc, unsigned char time);
unsigned char Schedule_getEntryWorkType(Schedules *s, unsigned char npc, unsigned char time);
int Schedule_getEntryX(Schedules *s, unsigned char npc, unsigned char time);
int Schedule_getEntryY(Schedules *s, unsigned char npc, unsigned char time);
int Schedule_getEntryRegion(Schedules *s, unsigned char npc, unsigned char time);

#endif
