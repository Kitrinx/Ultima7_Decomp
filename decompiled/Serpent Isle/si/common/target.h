#ifndef TARGET_H
#define TARGET_H

struct NPCPose;

class ShapeManager;
struct WorldView;
struct objref;

char far FindItemAtScreenPoint(objref *hit, int x, int y, WorldView *view, ShapeManager *shapes, char skipClickThrough);

extern long ShadowNpcBuffer;

void far AllocateNPCPoses(long *table);
void far GetNPCPose(long *table, int i, struct NPCPose *buf);

void far FlushPlayerInput(void);

#endif
