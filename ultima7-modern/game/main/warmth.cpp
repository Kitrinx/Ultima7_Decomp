/* Serpent Isle SI.EXE, overlay segment 253 (file offsets 0x06e200 to 0x06e54f, 847 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "objref.h"
#include "itemrec.h"
#include "wihh.h"
#include "itable.h"
#include "typelist.h"

/* How well an NPC's clothes keep out the cold; an NPC with nothing on its body loses 75. */
int16_t GetClothingWarmth(objref npc)
{
	int16_t warmth = 0;

	switch (objref(GetItemInSlot(npc, 12)).type()) {
	case TYPE_LEATHER_ARMOUR:
		warmth += 20;
		break;
	case TYPE_PLATE_ARMOUR:
		warmth -= 10;
		break;
	case TYPE_ANTIQUE_ARMOUR:
		warmth += 5;
		break;
	case TYPE_WHITE_BREASTPLATE:
		warmth -= 9;
		break;
	case TYPE_SCALE_ARMOUR:
		warmth -= 8;
		break;
	case TYPE_CHAIN_ARMOUR:
		warmth -= 5;
		break;
	case TYPE_MAGIC_ARMOR:
		warmth += 5;
		break;
	}
	if (objref(GetItemInSlot(npc, 2)).valid())
		switch (objref(GetItemInSlot(npc, 2)).frame()) {
		case 1:
		case 2:
		case 3:
		case 4:
			warmth += 70;
			break;
		case 0:
		case 5:
			warmth += 30;
			break;
		}
	switch (objref(GetItemInSlot(npc, 5)).type()) {
	case TYPE_LEATHER_GLOVES:
		if (objref(GetItemInSlot(npc, 5)).frame() > 0)
			warmth += 20;
		else
			warmth += 7;
		break;
	case TYPE_GAUNTLETS:
		warmth -= 5;
		break;
	}
	switch (objref(GetItemInSlot(npc, 4)).type()) {
	case TYPE_LEATHER_HELM:
		switch (objref(GetItemInSlot(npc, 4)).frame()) {
		case 0:
			warmth += 10;
			break;
		case 1:
			warmth += 35;
			break;
		case 2:
			warmth -= 8;
			break;
		case 3:
			warmth += 20;
			break;
		case 4:
			warmth += 35;
			break;
		}
		break;
	case TYPE_MAGIC_HELM:
	case TYPE_GREAT_HELM:
		warmth += 5;
		break;
	case TYPE_HELM_OF_LIGHT:
		warmth += 10;
		break;
	case TYPE_CRESTED_HELM: {
		switch (objref(GetItemInSlot(npc, 4)).frame()) {
		case 0:
			warmth += 5;
			break;
		case 1:
			warmth += 5;
			break;
		case 2:
			warmth += 15;
			break;
		}
		break;
	}
	}
	if (!objref(GetItemInSlot(npc, 13)).valid())
		warmth -= 75;
	else
		switch (objref(GetItemInSlot(npc, 13)).type()) {
		case TYPE_LEATHER_BOOTS:
			switch (objref(GetItemInSlot(npc, 13)).frame()) {
			case 0:
			case 4:
				warmth += 10;
				break;
			case 2:
				warmth -= 25;
				break;
			case 1:
				warmth -= 10;
				break;
			case 3:
				warmth += 20;
				break;
			case 6:
				warmth += 5;
				break;
			case 5:
				break;
			}
			break;
		}
	switch (objref(GetItemInSlot(npc, 14)).type()) {
	case TYPE_LEATHER_LEGGINGS:
		warmth += 10;
		break;
	case TYPE_MAGIC_LEGGINGS:
		warmth += 5;
		break;
	case TYPE_STOCKINGS:
		warmth += 4;
		break;
	case TYPE_CHAIN_LEGGINGS:
	case TYPE_PLATE_LEGGINGS:
		warmth -= 5;
		break;
	}
	return warmth;
}
