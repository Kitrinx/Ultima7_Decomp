/* Black Gate U7.EXE, overlay segment 243 (file offsets 0x06fbf0 to 0x07005b, 1131 bytes).
 * Borland C++ 2.0 -mm -O -G -P -d rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "dosio.h"
#include "sprite.h"
#include "text.h"
#include "u7event.h"
#include "item.h"
#include "type.h"
#include "gumpmgr.h"
#include "typelist.h"

/* a line of text read in pieces from pos */
struct LookScanner {
	char text[80];
	int pos;
	LookScanner() { text[0] = 0; pos = 0; }
	unsigned char empty() { return strcmp(text, "") == 0; }
	unsigned char has(char c) { return strchr(text, c) != 0; }
};

#define TYPE_CLASS(rec) (gItemTypeInfo[(rec).type()].typeClass)

char *DescriptFileName = "DESCRIPT.FLX";

/* add one character to the end of s */
void far AppendChar(char *s, char c)
{
	char *end = s + strlen(s);

	*end = c;
	end++;
	*end = 0;
}

/* add text entry table[n] to s, n held to the last of count entries */
void far AppendTextFromTable(char *s, int n, int count, int *table)
{
	if (n >= count)
		n = count - 1;
	strcat(s, GetGameText(2, table[n]));
}

/* add text entry first + n to s, n held to the last of count entries */
void far AppendTextEntry(char *s, int n, int count, int first)
{
	if (n >= count)
		n = count - 1;
	strcat(s, GetGameText(2, first + n));
}

/* add text entry same to s when a equals b, else entry other */
void far AppendTextChoice(char *s, int a, int b, int same, int other)
{
	if (a == b)
		strcat(s, GetGameText(2, same));
	else
		strcat(s, GetGameText(2, other));
}

/* copy text to out up to the next of the delimiters; step past it and return it */
char far ScanToDelimiter(LookScanner *sc, char *out, char *delims)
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
void far FormatName(char *out, char *fmt, ...)
{
	va_list args;

	if (fmt != WorkString) {
		va_start(args, fmt);
		vsprintf(WorkString, fmt, args);
	}
	strncpy(out, WorkString, 80);
}

/* The name of a type with frame and quantity, at most 79 characters. Names
 * read "article/base/singular/plural"; one without '/' is all base. */
void far ProduceItemDisplayName(char *out, unsigned type, unsigned char quantity, int frame)
{
	LookScanner name, base, result, article, single, plural;

	switch (type) {
	case TYPE_REAGENT:
		AppendTextEntry(name.text, frame, 8, 0);
		break;
	case TYPE_AMULET:
		AppendTextEntry(name.text, frame, 3, 8);
		break;
	case TYPE_FOOD:
		AppendTextEntry(name.text, frame, 32, 11);
		break;
	case TYPE_SEXTANT:
		AppendTextChoice(name.text, frame, 1, 43, 44);
		break;
	case TYPE_DESK_ITEM:
		AppendTextEntry(name.text, frame, 21, 45);
		break;
	case TYPE_M_AVATAR:
	case TYPE_F_AVATAR:
		strcat(result.text, GetGameText(2, 66));
		break;
	default:
		strcat(name.text, GetGameText(0, type));
		break;
	}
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
	if ((int) strlen(result.text) >= 80)
		out[79] = 0;
}

/* bark the name of the item PickWorldItem returns */
void far LookAtItem(void)
{
	objref obj;
	unsigned char quantity;
	int type, frame;
	unsigned char counted;

	if (!PickWorldItem(&obj)) {
		MouseState unusedState;

		unusedState = *GetLastMouseState();
		if (obj.valid()) {
			type = obj.type();
			frame = obj.frame();
			counted = TYPE_CLASS(obj) == TYPE_CLASS_QUANTITY;
			if (!counted)
				quantity = 0;
			else
				quantity = Item_getQuantity(&obj);
			LookScanner name;
			ProduceItemDisplayName(name.text, type, quantity, frame);
			SpriteManager_barkOnItem(&gSpriteManager, obj.off, name.text, 0, 15, 1);
		}
	}
}
