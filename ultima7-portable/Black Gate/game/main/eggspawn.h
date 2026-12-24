#ifndef EGGSPAWN_H
#define EGGSPAWN_H

#ifdef __cplusplus
#include "objref.h"
#endif

struct TypeFrame;
struct Coord;
struct EggRecord;
struct objref;

extern const uint8_t BehaviorAttackModes[5][4];
extern const uint8_t BehaviorAttackOdds[5][4];
extern int16_t SpawnGroupLeader;
uint8_t SpawnMonster(int16_t source, TypeFrame &typeFrame, Coord &x, Coord &y, int16_t z,
	uint8_t alignment, int8_t workType, int16_t *count, int16_t);
uint8_t SpawnObject(int16_t source, TypeFrame &typeFrame, Coord &x, Coord &y, int16_t z, uint8_t force);
void SpawnFromEgg(EggRecord *spawn, objref source, Coord x, Coord y);

/* The egg record's hatch chance and hatched flag (defined in C). */
#ifdef __cplusplus
extern "C" {
#endif
int16_t Egg_rollChance(EggRecord *egg);
void Egg_setHatched(objref *ref);
void Egg_clearHatched(objref *ref);
#ifdef __cplusplus
}
inline void Egg_clearHatched(objref ref) { Egg_clearHatched(&ref); }
#endif

#endif
