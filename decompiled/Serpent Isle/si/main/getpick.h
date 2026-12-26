#ifndef GETPICK_H
#define GETPICK_H

struct objref;
struct Coord;

char far HavePlayerSelect(objref *picked, Coord *px, Coord *py, int *pz);

#endif
