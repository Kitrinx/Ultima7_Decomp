#ifndef GETPICK_H
#define GETPICK_H

struct Coord;
struct objref;

char far HavePlayerSelect(objref *picked, Coord *px, Coord *py, int *pz);

#endif
