#ifndef U7IBUF_H
#define U7IBUF_H

#ifdef __cplusplus
#include "type.h"

struct TypeNumber {
	uint16_t bits;
	TypeNumber(uint16_t type) { bits = type; }
	int16_t height() { return gItemTypeInfo[bits & 0x3ff].height; }
};
#endif

extern uint8_t OinkMode;

#ifdef __cplusplus
extern "C" {
#endif
extern int16_t DeadPartyMembers[12];
extern uint8_t AvatarDontMove;
#ifdef __cplusplus
}
#endif
extern uint8_t ArmageddonDone;
extern int16_t CurrentVehicle;
extern int16_t ActiveBarge;
extern int16_t DeadPartyCount;
char * GetItemName(uint16_t ref);

#endif
