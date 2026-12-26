#ifndef GETPICK_H
#define GETPICK_H

struct objref;
struct Coord;

int8_t HavePlayerSelect(objref *picked, Coord *px, Coord *py, int16_t *pz);

#endif
