/* Serpent Isle SI.EXE, overlay segment 364 (file offsets 0x0b65b0 to 0x0b8127, 7031 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */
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
#include "typelist.h"

objref HitTargetItem;
Coord HitX, HitY;
int HitMissile;
unsigned char HitFromExplosion;
int NaturalDamage, HitZ, HitSourceItem;

static void far ApplyHit(objref attacker, int weaponNumber, int ammoNumber);

unsigned char far DeleteMatchingInventoryItems(objref container, int type, char quality, int frame)
{
	AreaSearch search;
	unsigned char deleted = 0;
	for (FindItemInContainer(&search, container, 0, type, quality, frame);
		search.found();
		FindItemInContainer(&search, container, 0, type, quality, frame)) {
		deleted = 1;
		Item_delete(&search.current);
	}
	return deleted;
}

void far ApplyMonsterHit(objref attacker, objref target, char damage)
{
	NaturalDamage = damage;
	HitTargetItem = target;
	HitX = Coord(Item_getX(target) + (GetFootprintX(target.ptr()->getTypeFrame()) >> 1));
	HitY = Coord(Item_getY(target) + (GetFootprintY(target.ptr()->getTypeFrame()) >> 1));
	HitZ = Item_getZ(&target) + (gItemTypeInfo[target.type()].height >> 1);
	HitFromExplosion = 0;
	if (attacker.valid() && !attacker.isNpc())
		HitSourceItem = attacker;
	else
		HitSourceItem = 0;
	ApplyHit(attacker, -1, 0);
}

void far ApplyHitAtCoords(objref attacker, Coord x, Coord y, int z, int weapon, int ammo, int missile)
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

void far ApplyWeaponHit(objref attacker, objref target, int weapon, int ammo, int missile, unsigned char fromExplosion)
{
	HitTargetItem = target;
	HitX = Coord(Item_getX(target) - (GetFootprintX(target.ptr()->getTypeFrame()) >> 1));
	HitY = Coord(Item_getY(target) - (GetFootprintY(target.ptr()->getTypeFrame()) >> 1));
	HitZ = Item_getZ(&target) + (gItemTypeInfo[target.type()].height >> 1);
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

static void far ApplyHit(objref attacker, int weaponNumber, int ammoNumber)
{
	WeaponRef weapon = weaponNumber;
	AmmoRef ammo = ammoNumber;
	NPCRef self;
	unsigned char damageType, explodes;
	int event;
	unsigned char strength, intelligence;
	int result, resist;
	unsigned char sleep, charm, curse, poison, paralyze, drainMana, drainHealth, effect7;
	unsigned char alignment, targetAlignment;
	int damage;

	if (weaponNumber == 0 && ammoNumber == 0)
		return;
	resist = 16;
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
		extern int HitMissile;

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
			} else if (!effect7) /* Borland: result unset if effect7 and damage != 0; stale [bp-14] */
				result = DealDamage(strength, damage, damageType, HitTargetItem, self);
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
					if (drainMana) {
						if (npc.isAvatar())
							npc.buffer()->mana = npc.buffer()->mana & 0xe0;
						else {
							Npc_setNoCastFlag(&npc);
							unsigned char deleted = DeleteMatchingInventoryItems(npc, TYPE_SP_KILL, FIND_ANY_QUALITY,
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
						&& (unsigned char)(gItemTypeInfo[HitTargetItem.type()].typeClass == TYPE_CLASS_HUMAN))
						npc.buffer()->hitPoints = RandomBetween(0, npc.buffer()->hitPoints);
				}
				if (effect7) {
					int script = 0;
					switch (objref(HitSourceItem).type()) {
					case TYPE_SERPENT_ARROW:
						script = 2013;
						break;
					case TYPE_TSERAMED_ARROW:
						script = 2017;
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
					AwardExperience(self, (long)result);
			}
		}
		if (!weapon.none() && event != 0)
			RunUsable(4, HitTargetItem, event);
	}
}

void far BreakHitItem(objref ref)
{
	int type = ref.type();
	if (type == TYPE_POWDER_KEG)
		ExplodePowderKeg(ref);
	else if (!PowderKegExploding)
		RunUsable(4, ref, 0x626);
}
