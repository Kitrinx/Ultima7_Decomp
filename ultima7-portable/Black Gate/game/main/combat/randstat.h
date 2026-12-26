#ifndef RANDSTAT_H
#define RANDSTAT_H

struct objref;
struct TypeFrame;

void RandomizeCreature(objref ref, TypeFrame &appearance);
inline void RandomizeCreature(objref ref, TypeFrame &&appearance) { RandomizeCreature(ref, appearance); }
void EquipCreatureByType(objref *ref);
uint8_t EquipCreature(objref ref, int16_t monsterIndex);

#endif
