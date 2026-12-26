#ifndef RANDSTAT_H
#define RANDSTAT_H

struct objref;
struct far TypeFrame;

void far RandomizeCreature(objref ref, TypeFrame far &appearance);
void far EquipCreatureByType(objref *ref);
unsigned char far EquipCreature(objref ref, int monsterIndex);

#endif
