#ifndef SLIME_H
#define SLIME_H

struct Coord;
struct Loc;
struct ItemId;
struct objref;

void OnMultipartRemoved(objref ref);
void OnMultipartPlaced(objref ref, Coord *x, Coord *y);
uint8_t OnMultipartStep(objref ref, Loc, Loc, int16_t);
uint8_t HasEvenCellPlacement(int16_t type);
uint8_t HasFixedFrames(int16_t type);
int16_t GetMultipartFrame(ItemId id, int16_t value);
ItemId GetMultipartTarget(ItemId original);

#endif
