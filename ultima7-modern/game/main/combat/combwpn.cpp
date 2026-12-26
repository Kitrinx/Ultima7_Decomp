/* Serpent Isle SI.EXE, overlay segment 364 (file offsets 0x0b65b0 to 0x0b8127, 7031 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

/* path: combwpn.c */
#include "u7port.h"
#include "typefram.h"
#include "lowlevel.h"
#include "itemrec.h"
#include "iteminfo.h"
#include "objref.h"
#include "u7npc.h"
#include "coord.h"
#include "daze.h"
#include "makemojo.h"
#include "random.h"
#include "actqueue.h"
#include "death.h"
#include "explode.h"
#include "powder.h"
#include "slime.h"
#include "special.h"
#include "u7sound.h"
#include "usehook.h"
#include "script.h"
#include "type.h"
#include "npcref.h"
#include "damage.h"
#include "item.h"
#include "weapons.h"
#include "ammo.h"
#include "search.h"
#include "sprite.h"
#include "rules.h"
#include "typelist.h"

objref HitTargetItem;
Coord HitX, HitY;
int16_t HitMissile;
uint8_t HitFromExplosion;
int16_t NaturalDamage, HitZ, HitSourceItem;

static void ApplyHit(objref attacker, int16_t weaponNumber, int16_t ammoNumber);

uint8_t DeleteMatchingInventoryItems(objref container, int16_t type, int8_t quality, int16_t frame)
{
	AreaSearch search;
	uint8_t deleted = 0;
	for (FindItemInContainer(&search, container, 0, type, quality, frame);
		search.found();
		FindItemInContainer(&search, container, 0, type, quality, frame)) {
		deleted = 1;
		Item_delete(&search.current);
	}
	return deleted;
}

void ApplyMonsterHit(objref attacker, objref target, int8_t damage)
{
	NaturalDamage = damage;
	HitTargetItem = target;
	HitX = Coord(Item_getX(target) + (GetFootprintX(Item_typeFrame(target)) >> 1));
	HitY = Coord(Item_getY(target) + (GetFootprintY(Item_typeFrame(target)) >> 1));
	HitZ = Item_getZ(&target) + (ShapeInfo(target.type())->height >> 1);
	HitFromExplosion = 0;
	if (attacker.valid() && !attacker.isNpc())
		HitSourceItem = attacker;
	else
		HitSourceItem = 0;
	ApplyHit(attacker, -1, 0);
}

void ApplyHitAtCoords(objref attacker, Coord x, Coord y, int16_t z, int16_t weapon, int16_t ammo, int16_t missile)
{
	HitTargetItem = 0;
	HitX = x;
	HitY = y;
	HitZ = z;
	HitFromExplosion = 0;
	if (missile == 0 && attacker.valid() && !attacker.isNpc()) {
		HitSourceItem = attacker;
		attacker = AvatarRef;
	} else {
		HitSourceItem = missile;
	}
	ApplyHit(attacker, weapon, ammo);
}

void ApplyWeaponHit(objref attacker, objref target, int16_t weapon, int16_t ammo, int16_t missile, uint8_t fromExplosion)
{
	HitTargetItem = target;
	HitX = Coord(Item_getX(target) - (GetFootprintX(Item_typeFrame(target)) >> 1));
	HitY = Coord(Item_getY(target) - (GetFootprintY(Item_typeFrame(target)) >> 1));
	HitZ = Item_getZ(&target) + (ShapeInfo(target.type())->height >> 1);
	HitSourceItem = missile;
	HitFromExplosion = fromExplosion;
	if (missile == 0 && attacker.valid() && !attacker.isNpc()) {
		HitSourceItem = attacker;
		attacker = AvatarRef;
	} else {
		HitSourceItem = missile;
	}
	ApplyHit(attacker, weapon, ammo);
}

/* An insect's bite takes a little health whatever the armour. Returns the experience for a victim it
 * fells, else -1. */
static int16_t DrainHealth(NPCRef npc, NPCRef attacker)
{
	int16_t reward = ReduceHealth(npc, RandomBetween(1, 3), DAMAGE_NORMAL, attacker);

	return reward ? reward : -1;
}

static void ApplyHit(objref attacker, int16_t weaponNumber, int16_t ammoNumber)
{
	WeaponRef weapon = weaponNumber;
	AmmoRef ammo = ammoNumber;
	NPCRef self;
	uint8_t damageType, explodes;
	int16_t event;
	uint8_t strength, intelligence;
	int16_t result = 0x123, resist;     /* what DOS found here after a sleep arrow, which sets no damage: 145 experience */
	uint8_t sleep, charm, curse, poison, paralyze, drainMana, drainHealth, effect7;
	uint8_t alignment, targetAlignment;
	int16_t damage;

	if (weaponNumber == 0 && ammoNumber == 0)
		return;
	resist = 16;
	if (!attacker.isNpc() && !weapon.none() && IsCannon(weapon->type))
		attacker = AvatarRef;
	if (attacker.isNpc()) {
		self.off = attacker.off;
		strength = self.strength();
		intelligence = self.intelligence();
		alignment = (self.buffer()->status & NPC_ALIGNMENT_MASK) >> 3;
	} else {
		(objref &)self = objref(0);
		strength = 0;
		intelligence = 16;
		alignment = ALIGNMENT_CHAOTIC;
	}
	if (weapon.none()) {
		damage = NaturalDamage;
		damageType = DAMAGE_NORMAL;
		explodes = 0;
		sleep = charm = curse = poison = paralyze = drainMana = drainHealth = effect7 = 0;
		event = 0;
	} else {
		damage = weapon->damage;
		damageType = weapon->damageType;
		explodes = weapon->explodes;
		event = weapon->usecode;
		sleep = weapon->sleep;
		charm = weapon->charm;
		curse = weapon->curse;
		poison = weapon->poison;
		paralyze = weapon->paralyze;
		drainMana = weapon->drainMana;
		drainHealth = weapon->drainHealth;
		effect7 = weapon->noDamage;
		if (!ammo.isNull()) {
			damage += ammo->damage;
			if (ammo.damageType())
				damageType = ammo.damageType();
			if (ammo.explodes())
				explodes = 1;
			if (ammo.sleep())
				sleep = 1;
			if (ammo.charm())
				charm = 1;
			if (ammo.curse())
				curse = 1;
			if (ammo.poison())
				poison = 1;
			if (ammo.paralyze())
				paralyze = 1;
			if (ammo.drainMana())
				drainMana = 1;
			if (ammo.drainHealth())
				drainHealth = 1;
			if (ammo.noDamage())
				effect7 = 1;
		}
	}
	if (!HitFromExplosion && explodes) {
		extern int16_t HitMissile;

		if (HitSourceItem != 0) {
			HitMissile = HitSourceItem;
			Item_detach(&objref(HitMissile));
		}
		Explode(attacker, HitX, HitY, HitZ, weaponNumber, ammoNumber, HitSourceItem);
		if (HitMissile != 0) {
			PlaceItem(&objref(HitMissile), HitX, HitY, HitZ);
			HitMissile = 0;
		}
	} else {
		if (HitTargetItem.valid()) {
			/* the initial alignment, so a charmed NPC counts for its own side */
			if (HitTargetItem.isNpc())
				targetAlignment = (NPCRef(HitTargetItem).buffer()->status & NPC_INITIAL_ALIGNMENT_MASK) >> 5;
			else
				targetAlignment = 4;
			if (weapon.none()) {
				result = DealDamage(strength, damage, DAMAGE_NORMAL, HitTargetItem, self);
			} else if (damage == 0) {
				result = -1;
				resist = intelligence;
			} else if (!effect7)
				result = DealDamage(strength, damage, damageType, HitTargetItem, self);
			else if (NoDamageHitMisses())
				result = -1;
			if (HitTargetItem.isNpc() && result != 0) {
				if (HitTargetItem.multipart()) {
					HitTargetItem = GetMultipartTarget(HitTargetItem);
				}
				NPCRef npc = HitTargetItem;
				/* protection wards off the weapon's effects */
				if (!npc.flag(NPC_PROTECTED)) {
					if (sleep && !RollToWin(npc.intelligence(), resist))
						PutToSleep(HitTargetItem);
					if (charm && !RollToWin(npc.intelligence(), resist))
						ApplyCharm(&NPCRef(HitTargetItem), alignment);
					if (curse && !RollToWin(npc.intelligence(), resist))
						ApplyCurse(HitTargetItem);
					if (poison && !RollToWin(npc.strength(), resist))
						ApplyPoison(HitTargetItem);
					if (paralyze && !RollToWin(npc.strength(), resist))
						ApplyParalysis(HitTargetItem);
					if (drainMana && !DrainStripsSpells()) {
						if ((uint8_t)(ShapeInfo(HitTargetItem.type())->typeClass == TYPE_CLASS_HUMAN))
							Npc_setMana(&npc, (uint8_t)RandomBetween(0, Npc_getMana(&npc)));
					} else if (drainMana) {
						if (npc.isAvatar())
							Npc_setMana(&npc, 0);
						else {
							Npc_setNoCastFlag(&npc);
							uint8_t deleted = DeleteMatchingInventoryItems(npc, TYPE_SP_KILL, FIND_ANY_QUALITY,
								FIND_ANY_FRAME);
							deleted = DeleteMatchingInventoryItems(npc, TYPE_SP_SCREWUP, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_SP_BANG, FIND_ANY_QUALITY, FIND_ANY_FRAME) ||
								deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_SP_ZAP, FIND_ANY_QUALITY, FIND_ANY_FRAME) ||
								deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_DOUSE, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_IGNITE, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_CURSE, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_SWORDSTRIKE, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_DISPEL, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_ENERGY_MIST, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_PARALYZE, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_POISON, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_TELEKINESIS, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_DEATH_BOLT, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_GLIMMER, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_DELAYED_EXPLOSION, FIND_ANY_QUALITY,
								FIND_ANY_FRAME)
								|| deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_DEATH_VORTEX, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_MAGIC_LIGHTNING, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							deleted = DeleteMatchingInventoryItems(npc, TYPE_FIRE_BOLT, FIND_ANY_QUALITY,
								FIND_ANY_FRAME) || deleted;
							if (deleted) {
								ClearAllBarks(npc);
								BarkLine(&npc, 155 + GenerateRandomIntegerInRange(3), 5);
							}
						}
					}
					if (drainHealth
						&& (uint8_t)(ShapeInfo(HitTargetItem.type())->typeClass == TYPE_CLASS_HUMAN))
						result = DrainHealth(npc, self);
				}
				if (effect7) {
					int16_t script = 0;
					switch (objref(HitSourceItem).type()) {
					case TYPE_SERPENT_ARROW:
						script = UsecodeHook(HOOK_MONITOR_HIT);
						break;
					case TYPE_TSERAMED_ARROW:
						script = UsecodeHook(HOOK_SLEEP_ARROW_HIT);
						break;
					}
					if (script)
						RunUsable(4, HitTargetItem, script);
				}
				if (damage > 0 && !(Item_getQualityFlags(&HitTargetItem) & QUALITY_BUSY)) {
					if ((HitTargetItem.multipart() && IsInSleepFrame(HitTargetItem)) ||
						(!HitTargetItem.multipart() && (self.frame() == 13 || self.frame() == 29)))
						ActionQueue.add(HitTargetItem, (char *)MakeScript(SCRIPT_BEND_FRAME, SCRIPT_STAND_FRAME,
							SCRIPT_END));
				}
			}
			if (result != 0 && result != -1) {
				if (targetAlignment != 4)
					NoteCombatAlignment(targetAlignment);
				if (attacker.isNpc())
					AwardExperience(self, (int32_t)result);
			}
		}
		if (!weapon.none() && event != 0)
			RunUsable(4, HitTargetItem, event);
	}
}

void BreakHitItem(objref ref)
{
	int16_t type = ref.type();
	if (type == TYPE_POWDER_KEG)
		ExplodePowderKeg(ref);
	else if (!PowderKegExploding)
		RunUsable(4, ref, UsecodeHook(HOOK_BREAK_ITEM));
}

extern "C" void ResetCombwpnGlobals(void)
{
	memset((void *)&HitTargetItem, 0, sizeof(HitTargetItem));
	memset((void *)&HitX, 0, sizeof(HitX));
	memset((void *)&HitY, 0, sizeof(HitY));
	HitMissile = 0;
	HitFromExplosion = 0;
	NaturalDamage = 0;
	HitZ = 0;
	HitSourceItem = 0;
}
