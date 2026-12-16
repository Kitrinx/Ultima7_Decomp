/* What a scripted run (--tas) asks of the game. Nothing here changes game state: an NPC that is
 * not in the cache is read from its stored copy, because loading it would evict another at
 * random and move the random sequence on. */
#include "u7port.h"
#include "plat.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "arena.h"
#include "iteminfo.h"
#include "objref.h"
#include "item.h"
#include "coord.h"
#include "npcref.h"
#include "u7npc.h"
#include "voonpc.h"
#include "mapview.h"
#include "target.h"
#include "u7manage.h"
#include "u7map.h"
#include "u7ibuf.h"
#include "movepath.h"
#include "gumpmgr.h"
#include "convmgr.h"
#include "usehook.h"
#include "main.h"
#include "palfade.h"
#include "gtimer.h"
#include "flags.h"
#include "partymov.h"
#include "activity.h"

extern objref AvatarRef;
extern uint8_t PendingSteps;

/* NPC n's record, or 0 when there is no such NPC. */
static NpcBuffer *peek_npc(int16_t n)
{
	static NpcBuffer copy;

	if (n < 0 || n >= NPC_COUNT || NpcItemRefs[n] == 0 || NpcCacheBuffers == 0)
		return 0;
	if (NpcSlotOf[n] != 255)
		return &NpcCacheBuffers[NpcSlotOf[n]];
	memcpy(&copy, LINEAR(NpcStore + n * (int32_t) sizeof(NpcBuffer)), sizeof copy);
	return &copy;
}

static objref npc_ref(int16_t n)
{
	return objref(NpcItemRefs[n]);
}

static int16_t game_loaded(void)
{
	return AvatarRef.valid() && NpcCacheBuffers != 0;
}

extern "C" int32_t plat_tas_value(const char *name, const int32_t *args, int16_t count, int16_t *ok)
{
	NpcBuffer *npc = 0;
	objref ref;

	*ok = 1;
	if (strcmp(name, "conversation") == 0)
		return ConversationMode;
	if (strcmp(name, "dialog") == 0)
		return DialogState;
	if (!game_loaded()) {
		*ok = 0;
		return 0;
	}
	if (strcmp(name, "idle") == 0)
		return PendingSteps == 0 && !AvatarDontMove && Autoroute == 0 && DialogState == 0
			&& ConversationMode == 0 && !UsableRunning && !PlayerActionSuspended && TimeAdvanceRate == 0;
	if (strcmp(name, "walking") == 0)
		return Autoroute != 0 || PendingSteps != 0;
	if (strcmp(name, "combat") == 0)
		return (npc = peek_npc(Item_getNpcNumber(&AvatarRef))) != 0 && npc->workType == WORK_COMBAT;
	if (strcmp(name, "x") == 0)
		return (int16_t) Item_getX(AvatarRef);
	if (strcmp(name, "y") == 0)
		return (int16_t) Item_getY(AvatarRef);
	if (strcmp(name, "z") == 0)
		return Item_getZ(&AvatarRef);
	if (strcmp(name, "hour") == 0)
		return GameTime.getHour();
	if (strcmp(name, "minute") == 0)
		return GameTime.getMinute();
	if (strcmp(name, "day") == 0)
		return GameTime.days;
	if (strcmp(name, "party") == 0)
		return PartySize;
	if (strcmp(name, "flag") == 0 && count == 1) {
		if (args[0] < 0 || args[0] > GameFlags.length()) {
			*ok = 0;
			return 0;
		}
		return GameFlags.get((int16_t) args[0]);
	}
	if (strncmp(name, "npc.", 4) == 0 && count == 1 && (npc = peek_npc((int16_t) args[0])) != 0) {
		ref = npc_ref((int16_t) args[0]);
		if (strcmp(name + 4, "x") == 0)
			return (int16_t) Item_getX(ref);
		if (strcmp(name + 4, "y") == 0)
			return (int16_t) Item_getY(ref);
		if (strcmp(name + 4, "z") == 0)
			return Item_getZ(&ref);
		if (strcmp(name + 4, "hp") == 0)
			return Item_getHitPoints(&ref);
		if (strcmp(name + 4, "dead") == 0)
			return (npc->status & NPC_DEAD) != 0;
		if (strcmp(name + 4, "party") == 0)
			return (npc->status & NPC_IN_PARTY) != 0;
	}
	*ok = 0;
	return 0;
}

static int16_t in_view(int16_t x, int16_t y)
{
	return x >= 0 && x < PLAT_SCREEN_WIDTH && y >= 0 && y < PLAT_SCREEN_HEIGHT;
}

extern "C" int16_t plat_tas_tile_point(int16_t x, int16_t y, int16_t z, int16_t *px, int16_t *py)
{
	if (!game_loaded())
		return 0;
	/* the middle of the cell, raised by its lift */
	WorldCoordsToScreen(Coord(x), Coord(y), px, py);
	*px -= 3 + 4 * z;
	*py -= 3 + 4 * z;
	return in_view(*px, *py);
}

/* The point nearest the middle of the NPC's base where the game's own search finds the NPC. */
extern "C" int16_t plat_tas_npc_point(int16_t n, int16_t *px, int16_t *py)
{
	objref target, hit;
	int16_t x0, y0, best = -1;

	if (!game_loaded() || peek_npc(n) == 0)
		return 0;
	target = npc_ref(n);
	if (!plat_tas_tile_point((int16_t) Item_getX(target), (int16_t) Item_getY(target), Item_getZ(&target), &x0, &y0))
		return 0;
	for (int16_t dy = -2; dy <= 40; dy += 2) {
		for (int16_t dx = -2; dx <= 24; dx += 2) {
			int16_t x = x0 - dx, y = y0 - dy, d = (dx - 4) * (dx - 4) + (dy - 10) * (dy - 10);

			if (!in_view(x, y) || (best >= 0 && d >= best))
				continue;
			FindItemAtScreenPoint(&hit, x, y, &MainWorldView, &gShapeManager, 0);
			if (hit == target) {
				best = d;
				*px = x;
				*py = y;
			}
		}
	}
	return best >= 0;
}

static void write_text(plat_tas_write_fn write, const char *format, ...)
{
	char line[512];
	va_list list;

	va_start(list, format);
	vsnprintf(line, sizeof line, format, list);
	va_end(list);
	write(line, (uint32_t) strlen(line));
}

static void write_npc(plat_tas_write_fn write, int16_t n)
{
	NpcBuffer *npc = peek_npc(n);
	objref ref = npc_ref(n);

	if (npc == 0)
		return;
	write_text(write, "npc %d %d %d %d hp %d status %04x work %d str %d dex %d int %d com %d mana %d exp %ld food %d sched %d\n",
		n, (int16_t) Item_getX(ref), (int16_t) Item_getY(ref), Item_getZ(&ref), Item_getHitPoints(&ref),
		npc->status, npc->workType, npc->strength, npc->dexterity, npc->intelligence, npc->combat,
		npc->mana, (long) npc->experience, npc->food, npc->currentSchedule);
}

extern "C" int16_t plat_tas_dump(const char *what, const int32_t *args, int16_t count, plat_tas_write_fn write)
{
	if (strcmp(what, "arena") == 0) {
		uint32_t start = count >= 1 ? (uint32_t) args[0] : 0;
		uint32_t length = count >= 2 ? (uint32_t) args[1] : LinearSize - start;

		if (LinearBase == 0 || start > LinearSize || length > LinearSize - start)
			return 0;
		write(LinearBase + start, length);
		return 1;
	}
	if (!game_loaded())
		return 0;
	if (strcmp(what, "flags") == 0) {
		write(GameFlags.bytes(), (uint32_t) (GameFlags.length() / 8 + 1));
		return 1;
	}
	if (strcmp(what, "npcs") == 0) {
		for (int16_t n = 0; n < NPC_COUNT; n++) {
			if (peek_npc(n) != 0)
				write_npc(write, n);
		}
		return 1;
	}
	if (strcmp(what, "state") == 0) {
		uint32_t sum = 0;

		for (int16_t i = 0; i <= GameFlags.length() / 8; i++)
			sum = sum * 31 + (uint8_t) GameFlags.bytes()[i];
		write_text(write, "avatar %d %d %d\n", (int16_t) Item_getX(AvatarRef), (int16_t) Item_getY(AvatarRef),
			Item_getZ(&AvatarRef));
		write_text(write, "time day %u %02u:%02u ticks %u\n", GameTime.days, GameTime.getHour(),
			GameTime.getMinute(), GameTime.ticks);
		write_text(write, "conversation %d dialog %d flags %08lx\n", ConversationMode, DialogState,
			(unsigned long) sum);
		write_text(write, "party %d\n", PartySize);
		for (int16_t i = 0; i < PartySize; i++)
			write_npc(write, Item_getNpcNumber(&PartyMembers[i]));
		return 1;
	}
	return 0;
}
