#ifndef SCHE_H
#define SCHE_H

struct Coord;

/* one entry: from time on, the NPC does type at x, y of region */
struct ScheduleEntry {
	uint8_t time:3;
	uint8_t type:5;
	uint8_t x;
	uint8_t y;
	uint8_t region;
};

/* every NPC's schedules: NPC i owns entries index[i] up to index[i + 1] */
struct Schedules {
	uint16_t count;
	uint16_t *index;
	ScheduleEntry *entries;
	Schedules() { index = 0; entries = 0; }
};

extern char *ScheduleFileName;
extern char *ScheduleTempFileName;
extern Schedules ScheduleTable;
uint8_t Schedule_hasEntry(Schedules *s, uint8_t npc, uint8_t n);

uint8_t Schedule_getWorkType(Schedules *s, uint8_t npc, uint8_t time);
uint8_t Schedule_getPlace(Schedules *s, uint8_t npc, uint8_t time, uint8_t *x,
	uint8_t *y, uint8_t *region);
uint8_t Schedule_getCoord(Schedules *s, uint8_t npc, uint8_t time, Coord *x, Coord *y);
uint8_t Schedule_findEntry(Schedules *s, uint8_t npc, uint8_t time);
uint8_t Schedule_getEntryWorkType(Schedules *s, uint8_t npc, uint8_t time);
int16_t Schedule_getEntryX(Schedules *s, uint8_t npc, uint8_t time);
int16_t Schedule_getEntryY(Schedules *s, uint8_t npc, uint8_t time);
int16_t Schedule_getEntryRegion(Schedules *s, uint8_t npc, uint8_t time);

#endif
