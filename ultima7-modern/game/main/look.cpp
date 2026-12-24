/* Serpent Isle SI.EXE, overlay segment 227 (file offsets 0x05f530 to 0x060fbd, 6797 bytes).
 * Borland C++ 2.0 -mm -O -G -P -d rebuilds it byte for byte as C++.
 * Filename and folder inferred.
 */

#include "u7port.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "dosio.h"
#include "text.h"
#include "item.h"
#include "type.h"
#include "npcref.h"
#include "death.h"
#include "u7manage.h"
#include "look.h"
#include "rules.h"
#include "typelist.h"

#define TYPE_CLASS(rec) (ShapeInfo((rec).type())->typeClass)

char *DescriptFileName = "DESCRIPT.FLX";

uint8_t HasNamedNpcBody(uint16_t npcNumber)
{
	if (npcNumber) {
		if (npcNumber < 5)
			return 1;
		if (npcNumber > 12 && npcNumber < 21)
			return 1;
		if (npcNumber > 25 && npcNumber < 66)
			return 1;
		if (npcNumber > 66 && npcNumber < 82)
			return 1;
		if (npcNumber > 12 && npcNumber < 21)
			return 1;
		if (npcNumber > 12 && npcNumber < 21)
			return 1;
		if (npcNumber > 142 && npcNumber < 151)
			return 1;
		if (npcNumber > 151 && npcNumber < 160)
			return 1;
		switch (npcNumber) {
		case 22:
		case 23:
		case 24:
		case 127:
		case 128:
		case 163:
		case 168:
		case 169:
		case 170:
		case 181:
		case 182:
		case 195:
		case 207:
		case 209:
		case 211:
		case 212:
		case 213:
		case 217:
		case 222:
		case 267:
		case 272:
		case 275:
		case 280:
		case 287:
		case 294:
			return 1;
		}
	}
	return 0;
}

/* add one character to the end of s */
void AppendChar(char *s, int8_t c)
{
	char *end = s + strlen(s);

	*end = c;
	end++;
	*end = 0;
}

/* add text entry table[n] to s, n held to the last of count entries */
void AppendTextFromTable(char *s, int16_t n, int16_t count, int16_t *table)
{
	if (n >= count)
		n = count - 1;
	strcat(s, GetGameText(2, table[n]));
}

/* add text entry first + n to s, n held to the last of count entries */
void AppendTextEntry(char *s, int16_t n, int16_t count, int16_t first)
{
	if (n >= count)
		n = count - 1;
	strcat(s, GetGameText(2, first + n));
}

/* add text entry same to s when a equals b, else entry other */
void AppendTextChoice(char *s, int16_t a, int16_t b, int16_t same, int16_t other)
{
	if (a == b)
		strcat(s, GetGameText(2, same));
	else
		strcat(s, GetGameText(2, other));
}

/* copy text to out up to the next of the delimiters; step past it and return it */
int8_t ScanToDelimiter(LookScanner *sc, char *out, char *delims)
{
	char *s;

	s = sc->text + sc->pos;
	while (*s != 0 && strchr(delims, *s) == 0) {
		AppendChar(out, *s);
		s++;
		sc->pos++;
	}
	if (*s != 0)
		sc->pos++;
	return *s;
}

/* print into the work string, then copy at most 80 characters to out */
void FormatName(char *out, char *fmt, ...)
{
	va_list args;

	if (fmt != WorkString) {
		va_start(args, fmt);
		vsprintf(WorkString, fmt, args);
	}
	strncpy(out, WorkString, 80);
}

/* Black Gate's names: a few types take their name from the frame, Black Gate's text numbers. */
static void ChooseBgName(char *name, char *result, uint16_t type, int16_t frame)
{
	switch (type) {
	case TYPE_REAGENT:
		AppendTextEntry(name, frame, 8, 0);
		break;
	case TYPE_AMULET:
		AppendTextEntry(name, frame, 3, 8);
		break;
	case TYPE_FOOD:
		AppendTextEntry(name, frame, 32, 11);
		break;
	case TYPE_SEXTANT:
		AppendTextChoice(name, frame, 1, 43, 44);
		break;
	case TYPE_DESK_ITEM:
		AppendTextEntry(name, frame, 21, 45);
		break;
	case TYPE_M_AVATAR:
	case TYPE_F_AVATAR:
		strcat(result, GetGameText(2, 66));
		break;
	default:
		strcat(name, GetGameText(0, type));
		break;
	}
}

/* An item's name, including its frame, quality and quantity. */
void ProduceItemDisplayName(char *out, objref *item, uint8_t quantity)
{
	LookScanner name, base, result, article, single, plural;
	uint16_t frame = item->frame();
	uint8_t quality = 0;
	char npcName[20];

	if (Item_hasQuality(item))
		quality = Item_getQuality(item);
	/* an item is named by its own game's rules and text */
	SetItemNameGame(ShapeGame(item->type()));
	if (ShapeGame(item->type()) == GAME_BG)
		ChooseBgName(name.text, result.text, item->type() & 0x3ff, frame);
	else if (item->isNpc() && !NPCRef(item->off).isAvatar()) {
		NPCRef npc(item->off);
		if (Npc_hasPolymorphFlag(&npc)) {
			int16_t shape = FindShapeRecord(item->type());
			if (shape == TYPE_M_AVATAR || shape == TYPE_F_AVATAR || shape > 1023 && shape < 1030)
				strcat(result.text, GetGameText(2, 325));
			else if (shape > 1029) {
				if (item->type() == TYPE_M_AVATAR)
					strcat(result.text, GetGameText(2, 325));
				else if (shape % 2)
					strcat(result.text, GetGameText(2, 383));
				else
					strcat(result.text, GetGameText(2, 382));
			} else
				strcat(name.text, GetGameText(0, shape));
		} else if (Npc_hasMetFlag(&npc)) {
			char *s = GetNpcBufferForIbo(&npc)->name;
			for (int8_t i = 0; i < 20; i++)
				npcName[i] = s[i];
			FormatName(name.text, npcName);
		} else
			strcat(name.text, GetGameText(0, item->type()));
	} else {
		switch (item->type() & 0x3ff) {
		case TYPE_REAGENT:
			AppendTextEntry(name.text, frame, 0x10, 0);
			break;
		case TYPE_MAGIC_PLANTS:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 129));
			else if (frame < 4)
				strcat(result.text, GetGameText(2, 130));
			else if (frame == 5)
				strcat(result.text, GetGameText(2, 131));
			else if (frame == 6)
				strcat(result.text, GetGameText(2, 132));
			break;
		case TYPE_MAGIC_ORBS:
			AppendTextEntry(name.text, frame, 0xd, 0x85);
			break;
		case TYPE_MAGE_FOOD:
			AppendTextEntry(name.text, frame, 5, 0x140);
			break;
		case TYPE_COOKING_UTENSILS:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 310));
			else if (frame < 4)
				strcat(result.text, GetGameText(2, 311));
			else if (frame < 6)
				strcat(result.text, GetGameText(2, 312));
			else if (frame < 8)
				strcat(result.text, GetGameText(2, 313));
			else if (frame == 8 || frame == 12 || frame == 16 || frame == 20)
				strcat(result.text, GetGameText(2, 314));
			else if (frame == 9 || frame == 13 || frame == 17 || frame == 21)
				strcat(result.text, GetGameText(2, 315));
			else if (frame == 10 || frame == 14 || frame == 18 || frame == 22)
				strcat(result.text, GetGameText(2, 316));
			else if (frame == 11 || frame == 15 || frame == 19 || frame == 23)
				strcat(result.text, GetGameText(2, 317));
			else if (frame & 1)
				strcat(result.text, GetGameText(2, 319));
			else
				strcat(result.text, GetGameText(2, 318));
			break;
		case TYPE_SLEEPING_POWDER:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 348));
			else if (frame == 3)
				strcat(result.text, GetGameText(2, 349));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_LEATHER_BOOTS:
			AppendTextEntry(name.text, frame, 7, 0x9c);
			break;
		case TYPE_LEATHER_HELM:
			AppendTextEntry(name.text, frame, 5, 0xa6);
			break;
		case TYPE_CRESTED_HELM:
			AppendTextEntry(name.text, frame, 3, 0xa3);
			break;
		case TYPE_GWANI_ARTIFACTS:
			if (frame < 3)
				strcat(result.text, GetGameText(2, 171));
			else if (frame < 6)
				strcat(result.text, GetGameText(2, 172));
			else if (frame == 6)
				strcat(result.text, GetGameText(2, 173));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_AMULET:
			AppendTextEntry(name.text, frame, 0xa, 0xae);
			break;
		case TYPE_KITCHEN_ITEM:
			AppendTextEntry(name.text, frame, 0x13, 0x16b);
			break;
		case TYPE_POTTED_PLANT:
			AppendTextEntry(name.text, frame, 0xa, 0x15f);
			break;
		case TYPE_BLACKROCK_SERPENT:
			AppendTextEntry(name.text, frame, 4, 0x92);
			break;
		case TYPE_SERPENT_ARTIFACT:
			AppendTextEntry(name.text, frame, 0x18, 0xc0);
			break;
		case TYPE_CLOTH_MAP:
			AppendTextEntry(name.text, frame, 6, 0x96);
			break;
		case TYPE_BEAR_SKULL:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 216));
			else
				strcat(result.text, GetGameText(2, 217));
			break;
		case TYPE_BED_EW:
		case TYPE_BED_NS:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 218));
			else if (frame == 2)
				strcat(result.text, GetGameText(2, 219));
			else if (frame == 4)
				strcat(result.text, GetGameText(2, 220));
			else if (frame == 5)
				strcat(result.text, GetGameText(2, 221));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BLOOD_TRAILS:
			if (frame == 24)
				strcat(result.text, GetGameText(2, 222));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_WOOD_FLOOR_1x1:
			if (frame == 19)
				strcat(result.text, GetGameText(2, 270));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_CHICKEN_COOP:
			if (frame == 4)
				strcat(result.text, GetGameText(2, 384));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_NPC_BODY_1:
		case TYPE_DEAD_BODIES:
		case TYPE_NPC_BODY_2:
		case TYPE_CREATURE_BODY_2:
		case TYPE_LARGE_BODY:
		case TYPE_CREATURE_BODY_1:
				if (HasNamedNpcBody(GetBodyNpc(*item))) {
					objref npc;
					GetNpcIbo(&npc, GetBodyNpc(*item));
					char *s = GetNpcBufferForIbo(&npc)->name;
					for (int8_t i = 0; i < 20; i++)
						npcName[i] = s[i];
					if (Npc_hasMetFlag(&npc)) {
						FormatName(name.text, npcName);
						strcat(name.text, GetGameText(2, 362));
					} else
						strcat(name.text, GetGameText(0, item->type()));
				} else
					strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BODY_PARTS:
			AppendTextEntry(name.text, frame, 0x13, 0xdf);
			break;
		case TYPE_BOTTLE:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 242));
			else if (frame == 9)
				strcat(result.text, GetGameText(2, 243));
			else if (frame == 16)
				strcat(result.text, GetGameText(2, 244));
			else if (frame == 17)
				strcat(result.text, GetGameText(2, 245));
			else if (frame == 18)
				strcat(result.text, GetGameText(2, 246));
			else if (frame == 20)
				strcat(result.text, GetGameText(2, 247));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_DREAM_CRYSTAL:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 345));
			else if (frame == 2)
				strcat(result.text, GetGameText(2, 346));
			else
				strcat(result.text, GetGameText(2, 347));
			break;
		case TYPE_BROKEN_ITEMS:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 248));
			else if (frame < 4)
				strcat(result.text, GetGameText(2, 249));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BRUSH:
			if (frame == 6)
				strcat(result.text, GetGameText(2, 250));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_CALTROPS:
			if (frame > 1 && frame < 4)
				strcat(result.text, GetGameText(2, 251));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_LIT_LIGHTSOURCE:
		case TYPE_SPENT_LIGHTSOURCE:
			strcat(name.text, GetGameText(2, (item->type() & 0x3ff) == TYPE_LIT_LIGHTSOURCE ? 343 : 344));
			/* Add the shared frame suffix. */
		case TYPE_LIGHTSOURCE:
			AppendTextEntry(name.text, frame, 0x11, 0x146);
			break;
		case TYPE_CHAIR_IMMOBILE:
			if (frame > 16 && frame < 23 && frame != 20 && frame != 21)
				strcat(result.text, GetGameText(2, 252));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_CHEST:
			if (frame > 3 && frame < 6)
				strcat(result.text, GetGameText(2, 253));
			else if (frame > 5 && frame < 8)
				strcat(result.text, GetGameText(2, 254));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_CLOAK:
			AppendTextEntry(name.text, frame, 6, 0xff);
			break;
		case TYPE_COFFIN:
			if (frame == 7)
				strcat(result.text, GetGameText(2, 261));
			else if (frame == 8)
				strcat(result.text, GetGameText(2, 262));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_STONES_COLORED:
			if (frame < 8)
				strcat(result.text, GetGameText(2, 263));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_RUG_8x8:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 264));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_DRUM:
			if (frame == 1 || frame == 2)
				strcat(result.text, GetGameText(2, 361));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BOOKSHELF_EW:
			if (frame == 6)
				strcat(result.text, GetGameText(2, 266));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_CLOSED_SLIDER_NS:
		case TYPE_CLOSED_SLIDER_EW:
			if (frame > 9 && frame < 15)
				strcat(result.text, GetGameText(2, 267));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SLIDER_EW:
		case TYPE_SLIDER_NS:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 267));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_WALL_COVERING_EW:
			if (frame > 5 && frame < 10)
				strcat(result.text, GetGameText(2, 268));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SHORT_FENCE_EW:
			if (frame == 3 || frame > 7 && frame < 12)
				strcat(result.text, GetGameText(2, 270));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_GARBAGE_1:
			if (frame > 20 && frame < 24)
				strcat(result.text, GetGameText(2, 271));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_I_4CEL_WALL_EW:
			if (frame == 11)
				strcat(result.text, GetGameText(2, 272));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BROKEN_COLUMNS:
			if (frame == 14)
				strcat(result.text, GetGameText(2, 273));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_PILLAR_2x2:
			if (frame == 11)
				strcat(result.text, GetGameText(2, 273));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_IRON_MAIDEN:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 274));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_LEVER:
			if (frame == 8 || frame == 9)
				strcat(result.text, GetGameText(2, 275));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_MAGIC_HELM:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 276));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_MAGIC_LENS:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 277));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_MOONS_EYE:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 278));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SERPENT_FLOOR_1x4_NS:
			if (frame == 5)
				strcat(result.text, GetGameText(2, 269));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_FALLEN_TREE_EW:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 309));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SHORT_FENCE_NS:
			if (frame == 3 || (frame > 7 && frame < 12))
				strcat(result.text, GetGameText(2, 270));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_PANPIPES:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 279));
			else if (frame == 4 || frame == 5)
				strcat(result.text, GetGameText(2, 280));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_PEDESTAL:
			if (frame == 8)
				strcat(result.text, GetGameText(2, 281));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_PLATE:
			if (frame == 9)
				strcat(result.text, GetGameText(2, 282));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_POT:
			if (frame == 5)
				strcat(result.text, GetGameText(2, 283));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_REEDS:
			if (frame == 11)
				strcat(result.text, GetGameText(2, 284));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SCROLL:
			if (frame == 2 || frame == 3)
				strcat(result.text, GetGameText(2, 285));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SERPENT_SLOTS:
			if (frame > 3 && frame < 8)
				strcat(result.text, GetGameText(2, 286));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SKIN_RUG:
			if (frame == 0 || frame == 8)
				strcat(result.text, GetGameText(2, 287));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SM_FIREPLACE:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 288));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SERPENT_CARVING:
			if (frame == 2 || frame == 3)
				strcat(result.text, GetGameText(2, 289));
			else if (frame == 4 || frame == 5)
				strcat(result.text, GetGameText(2, 290));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_STONE_FLOOR_1x1:
			if (frame == 20 || frame == 21)
				strcat(result.text, GetGameText(2, 291));
			else if (frame == 22)
				strcat(result.text, GetGameText(2, 292));
			else if (frame == 23)
				strcat(result.text, GetGameText(2, 293));
			else if (frame == 18 || frame == 19)
				strcat(result.text, GetGameText(2, 294));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BEAR_SKELETON:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 295));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_STATUES_2:
			if (frame < 2)
				strcat(result.text, GetGameText(2, 296));
			else if (frame < 4)
				strcat(result.text, GetGameText(2, 297));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_STOCKINGS:
			AppendTextEntry(name.text, frame, 2, 0x12a);
			break;
		case TYPE_SWAMP_PLANT:
			if (frame > 8 && frame < 19)
				strcat(result.text, GetGameText(2, 300));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SWITCH:
			if (frame > 5 && frame < 10)
				strcat(result.text, GetGameText(2, 275));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_TABLE_4x6x2:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 301));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_TABLE_5x3x2:
			if (frame == 6)
				strcat(result.text, GetGameText(2, 302));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_UNIQUE_KEY:
			if (frame == 23)
				strcat(result.text, GetGameText(2, 303));
			else if (frame == 21)
				strcat(result.text, GetGameText(2, 304));
			else if (frame == 22)
				strcat(result.text, GetGameText(2, 305));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_URN:
			if (frame < 2) {
				if (quality > 0 && quality < 218) {
					objref npc;
					GetNpcIbo(&npc, quality);
					char *s = GetNpcBufferForIbo(&npc)->name;
					for (int8_t i = 0; i < 20; i++)
						npcName[i] = s[i];
					FormatName(name.text, npcName);
					strcat(name.text, GetGameText(2, 350));
				} else
					strcat(result.text, GetGameText(2, 306));
			} else if (frame == 2)
				strcat(result.text, GetGameText(2, 307));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_WINE_PRESS:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 308));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_ARTIFACTS:
			AppendTextEntry(name.text, frame, 0xe, 0x73);
			break;
		case TYPE_SOUL_PRISM:
			AppendTextEntry(name.text, frame, 8, 0x6b);
			break;
		case TYPE_MAGIC_RINGS:
			AppendTextEntry(name.text, frame, 4, 0xb8);
			break;
		case TYPE_RING:
			AppendTextEntry(name.text, frame, 6, 0xbc);
			break;
		case TYPE_LUTE:
			if (frame == 2)
				strcat(result.text, GetGameText(2, 190));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_HOURGLASS:
			if (frame == 1)
				strcat(result.text, GetGameText(2, 191));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_BUCKET:
			if (quality == 0)
				AppendTextEntry(name.text, frame, 9, 91);
			else if (frame == 1)
				AppendTextEntry(name.text, quality - 9, 7, 100);
			else if (frame == 2)
				strcat(result.text, GetGameText(2, 100));
			else
				AppendTextEntry(name.text, frame, 9, 91);
			break;
		case TYPE_FOOD:
			AppendTextEntry(name.text, frame, 0x20, 0x10);
			break;
		case TYPE_SEXTANT:
			AppendTextChoice(name.text, frame, 1, 0x30, 0x31);
			break;
		case TYPE_DESK_ITEM:
			AppendTextEntry(name.text, frame, 0x1c, 0x32);
			break;
		case TYPE_ILLUSION_WALL_NS:
			if (frame == 17)
				strcat(result.text, GetGameText(2, 385));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_ILLUSION_WALL_EW:
			if (frame == 22)
				strcat(result.text, GetGameText(2, 385));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_GLASS_COUNTER_TOPS:
			if (frame == 26)
				strcat(result.text, GetGameText(2, 386));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_SICKLY_WALL:
			if (frame == 10)
				strcat(result.text, GetGameText(2, 387));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_FORCE_WALL:
			if (frame == 4)
				strcat(result.text, GetGameText(2, 387));
			else
				strcat(name.text, GetGameText(0, item->type()));
			break;
		case TYPE_M_AVATAR:
		case TYPE_F_AVATAR:
			strcat(result.text, GetGameText(2, 0x4e));
			break;
		default:
			strcat(name.text, GetGameText(0, item->type()));
			break;
		}
	}
	SetItemNameGame(-1);
	if (!name.empty()) {
		if (!name.has('/'))
			strncpy(base.text, name.text, 80);
		else {
			name.pos = 0;
			if (ScanToDelimiter(&name, article.text, "/") && ScanToDelimiter(&name, base.text, "/")) {
				ScanToDelimiter(&name, single.text, "/");
				ScanToDelimiter(&name, plural.text, "/");
			}
		}
		if (quantity > 1)
			FormatName(result.text, "%d %s%s", quantity, base.text, plural.text);
		else
			FormatName(result.text, "%s %s%s", article.text, base.text, single.text);
	}
	strncpy(out, result.text, 80);
	if ((int16_t) strlen(result.text) >= 80)
		out[79] = 0;
}

extern "C" void ResetLookGlobals(void)
{
	DescriptFileName = "DESCRIPT.FLX";
}
