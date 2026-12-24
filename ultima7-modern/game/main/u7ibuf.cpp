/* Serpent Isle SI.EXE, resident segment 35 (file offsets 0x019bff to 0x01a354, 1877 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Filename and folder inferred.
 */

#include "u7port.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "plat.h"
#include "dosio.h"
#include "datanode.h"
#include "item.h"
#include "easyfile.h"
#include "bogus.h"
#include "itembuf.h"
#include "loadreg.h"
#include "missile.h"
#include "text.h"
#include "u7sound.h"
#include "type.h"
#include "mapview.h"
#include "oops.h"
#include "u7ibuf.h"
#include "startitems.h"

/* ITEMNODE.DAT: the item buffer's free list and the loaded regions' item lists. */
struct ItemNodesSaver : DataNode {
	char *name();
	void load(char *dir);
	void save(char *dir);
};

/* U7IBUF.DAT: the item buffer. */
struct ItemBufferSaver : DataNode {
	char *name();
	void load(char *dir);
	void save(char *dir);
};

/* U7_OSTIA.DAT: loose game state. */
struct OstiaSaver : DataNode {
	char *name();
	void load(char *dir);
	void save(char *dir);
};

#define INFO(s) (*ShapeInfo(TypeFrame((s).bits).type()))
#define TYPE_CLASS(s) (INFO(s).typeClass)
#define CLASS_FLAGS(s) (ItemTypeClassFlags[TYPE_CLASS(s)])
#define IS_ANIMATED(s) ((int8_t) INFO(s).animated)
#define HEIGHT(s) (INFO(s).height)
#define IS_CLASS(s, c) ((int8_t) (TYPE_CLASS(s) == (c)))
#define IS_NPC(s) ((int8_t) ((CLASS_FLAGS(s) & CLASS_NPC) != 0))

int16_t DeadPartyMembers[12];
ItemNodesSaver ItemNodesFile;
ItemBufferSaver ItemBufferFile;
OstiaSaver OstiaFile;
char *const ItemNodeFileName = "ITEMNODE.DAT";
char *const U7IBufFileName = "U7IBUF.DAT";
char *const U7OstiaFileName = "U7_OSTIA.DAT";
char *const ItemGameFileName = "ITEMGAME.DAT";
uint8_t AvatarDontMove = 1;
uint8_t ArmageddonDone = 0;
int16_t ActiveSailor = 0;
int16_t CurrentVehicle = 0;
int16_t ActiveBarge = 0;
int16_t DeadPartyCount = 0;
uint8_t OinkMode = 0;

/* One bit per region: its item file has a newer copy waiting under .$$$. */
inline uint8_t IsRegionPending(uint8_t n)
{
	return SavedRegionBits[n / 8] & (1 << n % 8);
}

inline void ClearRegionPending(uint8_t n)
{
	SavedRegionBits[n / 8] &= ~(1 << n % 8);
}

/* An item's type: the low 10 bits of its typeFrame. */
inline uint16_t ItemType(objref r)
{
	return Item_shape(r);
}

char *ItemNodesSaver::name()
{
	return ItemNodeFileName;
}

void ItemNodesSaver::save(char *dir)
{
	int16_t fd;
	int16_t i;
	uint8_t region[2];
	char name[80];
	char tmp[80];

	fd = CreateFileOrFail(BuildPath(dir, ItemNodeFileName, 0));
	DosWrite(fd, -INT32_C(1), sizeof ItemFreeList, &ItemFreeList);
	DosWrite(fd, -INT32_C(1), sizeof ItemFreeCount, &ItemFreeCount);
	DosWrite(fd, -INT32_C(1), sizeof DetachedItems.off, &DetachedItems.off);
	DosWrite(fd, -INT32_C(1), sizeof ChunkItemLists, ChunkItemLists);
	DosWrite(fd, -INT32_C(1), sizeof LoadedRegions, LoadedRegions);
	DosWrite(fd, -INT32_C(1), sizeof CurrentRegion, &CurrentRegion);
	DosClose(fd);
	for (i = 0; i < 4; i++) {
		if (LoadedRegions[i] != NO_REGION) {
			region[0] = LoadedRegions[i];
			SaveRegion(region, i, 0);
		}
	}
	for (i = 0; i < 256; i++) {
		if (IsRegionPending(i)) {
			sprintf(name, IregPathFormat, i);
			strncpy(tmp, name, 80);
			strcat(tmp, ".$$$");
			if (!plat_file_rename(tmp, name))
				ReportInvalidSaveGame();
			ClearRegionPending(i);
		}
	}
}

void ItemNodesSaver::load(char *dir)
{
	int16_t fd;
	int16_t i;

	fd = OpenFileOrFail(BuildPath(dir, ItemNodeFileName, 0));
	DosRead(fd, -INT32_C(1), sizeof ItemFreeList, &ItemFreeList);
	DosRead(fd, -INT32_C(1), sizeof ItemFreeCount, &ItemFreeCount);
	DosRead(fd, -INT32_C(1), sizeof DetachedItems.off, &DetachedItems.off);
	DosRead(fd, -INT32_C(1), sizeof ChunkItemLists, ChunkItemLists);
	DosRead(fd, -INT32_C(1), sizeof LoadedRegions, LoadedRegions);
	DosRead(fd, -INT32_C(1), sizeof CurrentRegion, &CurrentRegion);
	DosClose(fd);
	for (i = 0; i < 256; i++)
		ClearRegionPending(i);
}

char *ItemBufferSaver::name()
{
	return U7IBufFileName;
}

/* Whether any item record comes from a game other than the played one. */
static uint8_t HasForeignItems(void)
{
	for (int16_t i = 0; i < ItemBufferCount; i++)
		if (ItemGameTypes[i] != PlayedGame())
			return 1;
	return 0;
}

/* Each record's game goes in ITEMGAME.DAT, written only when some item is foreign, so a one-game
 * save keeps the same files. */
void ItemBufferSaver::save(char *dir)
{
	int16_t fd;

	fd = CreateFileOrFail(BuildPath(dir, U7IBufFileName, 0));
	DosWrite(fd, -INT32_C(1), ItemBufferBytes, ItemBuffer);
	DosClose(fd);
	if (HasForeignItems()) {
		fd = CreateFileOrFail(BuildPath(dir, ItemGameFileName, 0));
		DosWrite(fd, -INT32_C(1), ItemBufferCount, ItemGameTypes);
		DosClose(fd);
	} else
		plat_file_remove(BuildPath(dir, ItemGameFileName, 0));
	SaveStartItems(dir);
}

void ItemBufferSaver::load(char *dir)
{
	int16_t fd;

	fd = OpenFileOrFail(BuildPath(dir, U7IBufFileName, 0));
	DosRead(fd, -INT32_C(1), ItemBufferBytes, ItemBuffer);
	DosClose(fd);
	memset(ItemGameTypes, PlayedGame(), sizeof ItemGameTypes);
	if (plat_file_exists(BuildPath(dir, ItemGameFileName, 0))) {
		fd = OpenFileOrFail(BuildPath(dir, ItemGameFileName, 0));
		DosRead(fd, -INT32_C(1), ItemBufferCount, ItemGameTypes);
		DosClose(fd);
		for (int16_t i = 0; i < ItemBufferCount; i++)
			if (ItemGameTypes[i] > GAME_SI)
				ItemGameTypes[i] = PlayedGame();
	}
	LoadStartItems(dir);
}

char *OstiaSaver::name()
{
	return U7OstiaFileName;
}

void OstiaSaver::save(char *dir)
{
	int16_t fd;

	fd = CreateFileOrFail(BuildPath(dir, U7OstiaFileName, 0));
	DosWrite(fd, -INT32_C(1), sizeof AvatarDontMove, &AvatarDontMove);
	DosWrite(fd, -INT32_C(1), sizeof CurrentVehicle, &CurrentVehicle);
	DosWrite(fd, -INT32_C(1), sizeof ArmageddonDone, &ArmageddonDone);
	DosWrite(fd, -INT32_C(1), sizeof ActiveSailor, &ActiveSailor);
	DosWrite(fd, -INT32_C(1), sizeof OinkMode, &OinkMode);
	DosWrite(fd, -INT32_C(1), sizeof CurrentMusic, &CurrentMusic);
	DosWrite(fd, -INT32_C(1), sizeof SpecialMusicPlaying, &SpecialMusicPlaying);
	DosWrite(fd, -INT32_C(1), sizeof MusicResume, &MusicResume);
	DosWrite(fd, -INT32_C(1), sizeof DeadPartyMembers, DeadPartyMembers);
	DosWrite(fd, -INT32_C(1), sizeof DeadPartyCount, &DeadPartyCount);
	DosWrite(fd, -INT32_C(1), sizeof ActiveBarge, &ActiveBarge);
	DosWrite(fd, -INT32_C(1), sizeof EarthquakeCount, &EarthquakeCount);
	DosWrite(fd, -INT32_C(1), sizeof ActiveMissiles, &ActiveMissiles);
	DosClose(fd);
}

void OstiaSaver::load(char *dir)
{
	int16_t fd;

	fd = OpenFileOrFail(BuildPath(dir, U7OstiaFileName, 0));
	DosRead(fd, -INT32_C(1), sizeof AvatarDontMove, &AvatarDontMove);
	DosRead(fd, -INT32_C(1), sizeof CurrentVehicle, &CurrentVehicle);
	DosRead(fd, -INT32_C(1), sizeof ArmageddonDone, &ArmageddonDone);
	DosRead(fd, -INT32_C(1), sizeof ActiveSailor, &ActiveSailor);
	DosRead(fd, -INT32_C(1), sizeof OinkMode, &OinkMode);
	DosRead(fd, -INT32_C(1), sizeof CurrentMusic, &CurrentMusic);
	DosRead(fd, -INT32_C(1), sizeof SpecialMusicPlaying, &SpecialMusicPlaying);
	DosRead(fd, -INT32_C(1), sizeof MusicResume, &MusicResume);
	DosRead(fd, -INT32_C(1), sizeof DeadPartyMembers, DeadPartyMembers);
	DosRead(fd, -INT32_C(1), sizeof DeadPartyCount, &DeadPartyCount);
	DosRead(fd, -INT32_C(1), sizeof ActiveBarge, &ActiveBarge);
	DosRead(fd, -INT32_C(1), sizeof EarthquakeCount, &EarthquakeCount);
	DosRead(fd, -INT32_C(1), sizeof ActiveMissiles, &ActiveMissiles);
	DosClose(fd);
}

/* 1 for animated types and class-14 types of height 1, 2 for NPC types, else 0. */
uint8_t GetShapeFrameKind(uint16_t type)
{
	TypeNumber s = type;

	if (IS_ANIMATED(s) || (IS_CLASS(s, TYPE_CLASS_BUILDING) && HEIGHT(s) == 1))
		return 1;
	if (IS_NPC(s))
		return 2;
	return 0;
}

/* The name of an item's type. */
char * GetItemName(uint16_t ref)
{
	return GetGameText(0, ItemType(ref));
}

extern "C" void ResetU7ibufGlobals(void)
{
	memset(DeadPartyMembers, 0, sizeof(DeadPartyMembers));
	memset((void *)&ItemNodesFile, 0, sizeof(ItemNodesFile));
	memset((void *)&ItemBufferFile, 0, sizeof(ItemBufferFile));
	memset((void *)&OstiaFile, 0, sizeof(OstiaFile));
	AvatarDontMove = 1;
	ArmageddonDone = 0;
	ActiveSailor = 0;
	CurrentVehicle = 0;
	ActiveBarge = 0;
	DeadPartyCount = 0;
	OinkMode = 0;
}

extern "C" void ConstructU7ibufGlobals(void)
{
	new (&ItemNodesFile) ItemNodesSaver();
	new (&ItemBufferFile) ItemBufferSaver();
	new (&OstiaFile) OstiaSaver();
}
