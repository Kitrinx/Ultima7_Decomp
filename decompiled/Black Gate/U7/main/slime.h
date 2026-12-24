#ifndef SLIME_H
#define SLIME_H

struct Coord;
struct Loc;
struct ItemId;
struct objref;

void OnMultipartRemoved(objref ref);
void OnMultipartPlaced(objref ref, Coord *x, Coord *y);
unsigned char OnMultipartStep(objref ref, Loc, Loc, int);
unsigned char HasEvenCellPlacement(int type);
unsigned char HasFixedFrames(int type);
int GetMultipartFrame(ItemId id, int value);
ItemId GetMultipartTarget(ItemId original);

#endif
