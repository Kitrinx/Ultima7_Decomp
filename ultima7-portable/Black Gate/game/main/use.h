#ifndef USE_H
#define USE_H

#ifdef __cplusplus
#include "objref.h"
#endif

struct Coord;
struct objref;

uint8_t Item_canBeOpened(objref object);
void Use(objref *object, Coord x, Coord y, int16_t z);
void Item_setDefaultAttackMode(objref *object, uint8_t mode);
uint16_t Item_getDefaultAttackMode(objref *object);
void Item_setAttackMode(objref *object, uint8_t mode);
uint16_t Item_getAttackMode(objref *object);
uint8_t Item_isPartyMember(objref object);

#ifdef __cplusplus
inline void Item_setDefaultAttackMode(objref object, uint8_t mode) { Item_setDefaultAttackMode(&object, mode); }
inline uint16_t Item_getDefaultAttackMode(objref object) { return Item_getDefaultAttackMode(&object); }
inline void Item_setAttackMode(objref object, uint8_t mode) { Item_setAttackMode(&object, mode); }
inline uint16_t Item_getAttackMode(objref object) { return Item_getAttackMode(&object); }
#endif

#endif
