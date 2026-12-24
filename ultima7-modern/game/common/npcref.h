#ifndef NPCREF_H
#define NPCREF_H

#include "objref.h"
#include "iteminfo.h"
#include "u7npc.h"

/* An item known to be an NPC. */
struct NPCRef : objref {
	NPCRef() {}
	NPCRef(objref r) { off = r.off; }

	NpcBuffer *buffer();
	void changeFlags(uint16_t clear, uint16_t set);
	uint8_t flag(uint16_t mask);
	int16_t number();
	uint8_t isAvatar();
	uint8_t strength();
	uint8_t dexterity();
	uint8_t intelligence();
	uint8_t combat();
	uint8_t unconscious();
	void charm(uint8_t side);
	void uncharm();
	void wakeUp();
	uint8_t invisible();
	uint8_t hasMetFlag();
	void setMetFlag();
	void clearMetFlag();
	uint8_t hasTournamentFlag();
	void setTournamentFlag();
	void clearTournamentFlag();
	uint8_t hasZombieFlag();
	void setZombieFlag();
	void clearZombieFlag();
	uint8_t hasNoCastFlag();
	void setNoCastFlag();
	void clearNoCastFlag();
	uint8_t hasPolymorphFlag();
	void setPolymorphFlag();
	void clearPolymorphFlag();
	uint8_t hasCombatLowFlag();
	void setCombatLowFlag();
	void clearCombatLowFlag();
	uint8_t hasReadFlag();
	void setReadFlag();
	void clearReadFlag();
	uint8_t hasPetraFlag();
	void setPetraFlag();
	void clearPetraFlag();
	uint8_t hasFreezeFlag();
	void setFreezeFlag();
	void clearFreezeFlag();
};

void Item_moveOffMap(objref *ref);
void GetNpcIbo(objref *ref, int16_t number);
uint8_t Npc_isMale(objref *ref);

void Npc_freeNumber(objref *ref);
void Npc_freeMonsterNumber(objref *ref);
uint8_t Item_isAvatar(objref *ref);
int16_t Item_getNpcNumber(objref *ref);
uint8_t IsNpcUnconscious(objref *ref);
void Npc_changeFood(objref *ref, int8_t amount);

inline NpcBuffer *NPCRef::buffer() { return GetNpcBufferForIbo(this); }
inline void NPCRef::changeFlags(uint16_t clear, uint16_t set) { ChangeStatus(this, clear, set); }
inline uint8_t NPCRef::flag(uint16_t mask) { return HasStatus(this, mask); }
inline int16_t NPCRef::number() { return Item_getNpcNumber(this); }
inline uint8_t NPCRef::isAvatar() { return Item_isAvatar(this); }
inline uint8_t NPCRef::strength() { return Npc_getStrength(this); }
inline uint8_t NPCRef::dexterity() { return Npc_getDexterity(this); }
inline uint8_t NPCRef::intelligence() { return Npc_getIntelligence(this); }
inline uint8_t NPCRef::combat() { return Npc_getCombat(this); }
inline uint8_t NPCRef::unconscious() { return IsNpcUnconscious(this); }

struct NpcView;

void StoreNpcViewRecord(int32_t *address, int16_t index, NpcView *record);

struct Coord;

void Npc_setCoordTarget(objref *ref, Coord x, Coord y, int16_t z);

int16_t Npc_getTargetWeapon(objref *ref);

extern const int16_t FacingFrameOffsets[];
extern objref AvatarRef;
extern int16_t FreeNpcNumbers;
extern int16_t FreeMonsterNumbers;
extern NpcBufferPool NpcPool;
extern NpcBuffer NullNpcBuffer;
NpcBuffer * GetNpcBufferForIbo(objref *ref);
void Npc_allocateNumber(objref *ref);
void Npc_allocateMonsterNumber(objref *ref);
uint8_t Npc_getStrength(objref *ref);
uint8_t Npc_getDexterity(objref *ref);
uint8_t Npc_getIntelligence(objref *ref);
uint8_t Npc_getCombat(objref *ref);
int16_t Npc_getLevel(objref *ref);
uint8_t CreateNpc(objref *ref, TypeFrame &shape, CellCoord x, CellCoord y, int16_t z);
void Npc_setNumber(objref *ref, uint16_t number);
uint8_t Npc_hasItemTarget(objref *ref);
int16_t Npc_getItemTarget(objref *ref);
void Npc_getTargetCoords(objref *ref, int16_t *x, int16_t *y, int16_t *z);
void Npc_setItemTarget(objref *ref, int16_t target);
void Npc_setTargetWeapon(objref *ref, uint16_t value);
void Npc_setMale(objref *ref);
void Npc_setFemale(objref *ref);

uint8_t Npc_hasMetFlag(objref *ref);
void Npc_setMetFlag(objref *ref);
void Npc_clearMetFlag(objref *ref);
uint8_t Npc_hasNoCastFlag(objref *ref);
void Npc_setNoCastFlag(objref *ref);
void Npc_clearNoCastFlag(objref *ref);
uint8_t Npc_getSkinColor(objref *ref);
void Npc_setSkinColor(objref *ref, uint8_t value);
uint8_t Npc_hasZombieFlag(objref *ref);
void Npc_setZombieFlag(objref *ref);
void Npc_clearZombieFlag(objref *ref);
uint8_t Npc_hasFreezeFlag(objref *ref);
void Npc_setFreezeFlag(objref *ref);
void Npc_clearFreezeFlag(objref *ref);
uint8_t Npc_hasReadFlag(objref *ref);
void Npc_setReadFlag(objref *ref);
void Npc_clearReadFlag(objref *ref);
uint8_t Npc_hasPetraFlag(objref *ref);
void Npc_setPetraFlag(objref *ref);
void Npc_clearPetraFlag(objref *ref);
uint8_t Npc_hasCombatLowFlag(objref *ref);
void Npc_setCombatLowFlag(objref *ref);
void Npc_clearCombatLowFlag(objref *ref);
uint8_t Npc_hasPolymorphFlag(objref *ref);
void Npc_setPolymorphFlag(objref *ref);
void Npc_clearPolymorphFlag(objref *ref);
uint8_t Npc_hasTournamentFlag(objref *ref);
void Npc_setTournamentFlag(objref *ref);
void Npc_clearTournamentFlag(objref *ref);
uint8_t Npc_getTemperature(objref *ref);
void Npc_setTemperature(objref *ref, uint8_t value);
void Npc_incrementTemperature(objref *ref);
void Npc_decrementTemperature(objref *ref);
uint8_t Npc_packedManaLowRange(objref *ref);
uint8_t Npc_packedManaMiddleRange(objref *ref);
uint8_t Npc_packedManaUpperRange(objref *ref);
uint8_t Npc_packedManaHighRange(objref *ref);
void Npc_setBaseStrength(objref *ref, uint8_t value);
void Npc_setBaseIntelligence(objref *ref, uint8_t value);
void Npc_setBaseCombat(objref *ref, uint8_t value);
uint8_t Npc_getMana(objref *ref);
void Npc_setMana(objref *ref, uint8_t value);
uint8_t Npc_getMagic(objref *ref);
void Npc_setMagic(objref *ref, uint8_t value);
uint8_t Npc_getId(objref *ref);
void Npc_setId(objref *ref, uint8_t value);

void CharmNpc(objref *npc, uint8_t side);
void UncharmNpc(objref *npc);
void WakeUpNpc(objref *npc);
uint8_t Item_getQualityFlags(objref *ref);

inline void NPCRef::charm(uint8_t side) { CharmNpc(this, side); }
inline void NPCRef::uncharm() { UncharmNpc(this); }
inline void NPCRef::wakeUp() { WakeUpNpc(this); }
inline uint8_t NPCRef::invisible() { return Item_getQualityFlags(this) & QUALITY_INVISIBLE; }
inline uint8_t NPCRef::hasMetFlag() { return Npc_hasMetFlag(this); }
inline void NPCRef::setMetFlag() { Npc_setMetFlag(this); }
inline void NPCRef::clearMetFlag() { Npc_clearMetFlag(this); }
inline uint8_t NPCRef::hasTournamentFlag() { return Npc_hasTournamentFlag(this); }
inline void NPCRef::setTournamentFlag() { Npc_setTournamentFlag(this); }
inline void NPCRef::clearTournamentFlag() { Npc_clearTournamentFlag(this); }
inline uint8_t NPCRef::hasZombieFlag() { return Npc_hasZombieFlag(this); }
inline void NPCRef::setZombieFlag() { Npc_setZombieFlag(this); }
inline void NPCRef::clearZombieFlag() { Npc_clearZombieFlag(this); }
inline uint8_t NPCRef::hasNoCastFlag() { return Npc_hasNoCastFlag(this); }
inline void NPCRef::setNoCastFlag() { Npc_setNoCastFlag(this); }
inline void NPCRef::clearNoCastFlag() { Npc_clearNoCastFlag(this); }
inline uint8_t NPCRef::hasPolymorphFlag() { return Npc_hasPolymorphFlag(this); }
inline void NPCRef::setPolymorphFlag() { Npc_setPolymorphFlag(this); }
inline void NPCRef::clearPolymorphFlag() { Npc_clearPolymorphFlag(this); }
inline uint8_t NPCRef::hasCombatLowFlag() { return Npc_hasCombatLowFlag(this); }
inline void NPCRef::setCombatLowFlag() { Npc_setCombatLowFlag(this); }
inline void NPCRef::clearCombatLowFlag() { Npc_clearCombatLowFlag(this); }
inline uint8_t NPCRef::hasReadFlag() { return Npc_hasReadFlag(this); }
inline void NPCRef::setReadFlag() { Npc_setReadFlag(this); }
inline void NPCRef::clearReadFlag() { Npc_clearReadFlag(this); }
inline uint8_t NPCRef::hasPetraFlag() { return Npc_hasPetraFlag(this); }
inline void NPCRef::setPetraFlag() { Npc_setPetraFlag(this); }
inline void NPCRef::clearPetraFlag() { Npc_clearPetraFlag(this); }
inline uint8_t NPCRef::hasFreezeFlag() { return Npc_hasFreezeFlag(this); }
inline void NPCRef::setFreezeFlag() { Npc_setFreezeFlag(this); }
inline void NPCRef::clearFreezeFlag() { Npc_clearFreezeFlag(this); }

#endif
