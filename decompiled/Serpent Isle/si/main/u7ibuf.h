#ifndef U7IBUF_H
#define U7IBUF_H

#ifdef __cplusplus
#include "type.h"

struct TypeNumber {
	unsigned bits;
	TypeNumber(unsigned type) { bits = type; }
	int height() { return gItemTypeInfo[bits & 0x3ff].height; }
};
#endif

extern unsigned char OinkMode;

extern int DeadPartyMembers[12];
extern unsigned char AvatarDontMove;
extern unsigned char ArmageddonDone;
extern int CurrentVehicle;
extern int ActiveBarge;
extern int DeadPartyCount;
char *far GetItemName(unsigned ref);

#endif
