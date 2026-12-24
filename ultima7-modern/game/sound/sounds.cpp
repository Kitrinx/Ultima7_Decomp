/* Serpent Isle SI.EXE, resident segment 108 (file offsets 0x039d04 to 0x03a663, 2399 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

/* path: sounds.c */
#include "u7port.h"
#include "plat.h"
#include <stdlib.h>
#include "collide.h"
#include "datanode.h"
#include "systimer.h"
#include "random.h"
#include "coord.h"
#include "item.h"
#include "sounds.h"
#include "gtimer.h"
#include "u7ibuf.h"
#include "u7sound.h"
#include "npcref.h"
#include "gametype.h"
#include "../blackgate/sound/bgsound.h"
#include "typelist.h"
#include <new>

#define CONTINUOUS_SOUNDS   10

/* A clock strikes the hour: one chime every ten steps, as many as the hour on a twelve-hour clock. */
inline uint8_t ChimeDue()
{
	int16_t step = GameTime.ticks % TICKS_PER_HOUR / GameTime.rate;

	return step % 10 == 0 && (uint16_t)(step / 10) <= (GameTime.getHour() + 11) % 12;
}

uint8_t WaterWheelPlayed = 0, MillStonePlayed = 0;
extern "C" uint8_t QuietWeapons = 1;
/* The effect each continuous sound loops. */
const uint8_t ContinuousSoundSfx[CONTINUOUS_SOUNDS] = {23, 26, 50, 54, 55, 96, 101, 107, 115, 133};
/* The world renderer supplies the previous animation frame. */
int16_t AnimationPhase;
/* The nearest distance asked for this pass and the distance playing; 0 is silence. */
int16_t ContinuousSoundRequest[CONTINUOUS_SOUNDS], ContinuousSoundVolume[CONTINUOUS_SOUNDS];
int16_t UnusedContinuousSound[CONTINUOUS_SOUNDS];

void ResetContinuousSounds()
{
	for (int16_t i = 0; i < CONTINUOUS_SOUNDS; i++) {
		ContinuousSoundRequest[i] = 0;
		ContinuousSoundVolume[i] = 0;
		UnusedContinuousSound[i] = 0;
	}
}

/* Keep the nearest source of each continuous sound. */
void RequestContinuousSound(uint8_t which, int16_t distance, int16_t pan)
{
	if (distance < 1)
		distance = 1;
	if (ContinuousSoundRequest[which] == 0 || ContinuousSoundRequest[which] > distance)
		ContinuousSoundRequest[which] = distance;
}

/* Start, stop or change each continuous sound to suit the nearest source asked for this pass. */
void UpdateContinuousSounds()
{
	if (SpecialMusicPlaying)
		return;
	for (int16_t i = 0; i < CONTINUOUS_SOUNDS; i++) {
		uint8_t sound = ContinuousSoundSfx[i];
		int16_t volume = ContinuousSoundRequest[i];
		int16_t baseVolume;
		if (ContinuousSoundVolume[i] != volume) {
			if (ContinuousSoundVolume[i] == 0) {
				baseVolume = (uint8_t)(MusicDevice == MUSIC_DEVICE_MT32 ?
					Mt32SfxVolumes[sound] : AdlibSfxVolumes[sound]);
				PlaySfx(sound, baseVolume, 64);
				SetSfxVolume(sound, baseVolume, volume);
			} else if (volume == 0)
				StopSfx(sound, 255, 1);
			else
				SetSfxVolume(sound, ContinuousSoundVolume[i], volume);
		}
		ContinuousSoundVolume[i] = ContinuousSoundRequest[i];
		ContinuousSoundRequest[i] = 0;
	}
}

/* The sound an item of this type makes nearby, at a volume and pan set by its distance. */
void PlayItemAmbientSound(uint16_t type, int16_t frame, int16_t dx, int16_t dy, bool playOneShots)
{
	int16_t pan;
	uint8_t sound;
	int16_t distance;

	if (PlayedGame() == GAME_BG)
		return BgSound::PlayItemAmbientSound(type, frame, dx, dy, playOneShots);
	if (SpecialMusicPlaying)
		return;
	if (MusicDevice == 0 || !SfxEnabled)
		return;
	pan = 64;
	sound = SFX_NONE;
	if (MusicDevice == MUSIC_DEVICE_MT32)
		distance = abs(dx) * 3 + abs(dy) * 3;
	else
		distance = abs(dx) * 2 + abs(dy) * 2;
	pan = 64 - dx * 2;
	/* a wide view reaches past full right */
	if (pan < 0)
		pan = 0;
	switch (type) {
	case TYPE_MOONS_EYE:
		if (frame == 0)
			RequestContinuousSound(6, distance, pan);
		return;
	case TYPE_WEIRD_DREAM_REALM_STUFF:
		if (frame >= 0 && frame < 12)
			RequestContinuousSound(1, distance, pan);
		return;
	case TYPE_MOONGATE_RED:
		RequestContinuousSound(4, distance, pan);
		return;
	case TYPE_FAWN_FOUNTAIN: case TYPE_POOL:
		RequestContinuousSound(2, distance, pan);
		return;
	}
	/* the chime follows the game's clock, not the animation */
	if (!playOneShots && !(type == TYPE_GRANDFATHER_CLOCK_NS && ChimeDue()))
		return;
	switch (type) {
	case TYPE_FIREPIT:
		if (frame != 0 && GenerateRandomIntegerInRange(100) < 5)
			sound = GenerateRandomIntegerInRange(3) + 45;
		break;
	case TYPE_CAMPFIRE:
		if (frame != 0 && GenerateRandomIntegerInRange(100) < 5)
			sound = GenerateRandomIntegerInRange(3) + 45;
		break;
	case TYPE_BAR_B_Q:
		if (GenerateRandomIntegerInRange(100) < 5)
			sound = GenerateRandomIntegerInRange(3) + 45;
		break;
	case TYPE_FIRE_PILLAR: case TYPE_FIRE_SWORD: case TYPE_FIREDOOM_STAFF: case TYPE_BLUE_FLAME:
	case TYPE_FIRE_WAND: case TYPE_FIRE_FIELD: case TYPE_BURNING_URN:
		if ((type == TYPE_FIRE_SWORD || type == TYPE_FIREDOOM_STAFF) && QuietWeapons)
			break;
		if (GenerateRandomIntegerInRange(100) < 20)
			sound = GenerateRandomIntegerInRange(3) + 45;
		break;
	/* surf */
	case TYPE_SURF_1: case TYPE_SURF_2: case TYPE_SURF_3: case TYPE_SURF_4: case TYPE_SURF_5: case TYPE_SURF_7:
	case TYPE_SURF_8: case TYPE_SURF_9: case TYPE_SURF_10: case TYPE_SURF_11: case TYPE_SURF_12:
	case TYPE_SURF_14: case TYPE_SURF_13: case TYPE_SURF_15: case TYPE_SURF_16:
		if (GenerateRandomIntegerInRange(100) < 40)
			sound = 109;
		break;
	/* bubbles */
	case TYPE_SWAMP_BUBBLE_2:
		if (frame == 1 && GenerateRandomIntegerInRange(100) < 10)
			sound = GenerateRandomIntegerInRange(5) + 110;
		break;
	/* grandfather clocks: tick, tock, and the chime on the hour */
	case TYPE_GRANDFATHER_CLOCK_NS:
		if (frame == 2 || frame == 8)
			sound = 117;
		else if (frame == 5 || frame == 11)
			sound = 118;
		if (ChimeDue())
			sound = 16;
		break;
	case TYPE_BARRIER: case TYPE_FIELD_ENERGY:
		if (GenerateRandomIntegerInRange(100) < 20)
			sound = 71;
		break;
	case TYPE_SLIME:
		if (GenerateRandomIntegerInRange(100) < 5)
			sound = GenerateRandomIntegerInRange(5) + 110;
		break;
	case TYPE_LG_STALAG: case TYPE_SM_STALAG:
		if (GenerateRandomIntegerInRange(100) < 5)
			sound = 103;
		break;
	case TYPE_FIELD_POISON: case TYPE_FIELD_SLEEP:
		if (GenerateRandomIntegerInRange(100) < 20)
			sound = 129;
		break;
	case TYPE_FORCE_WALL:
		if (GenerateRandomIntegerInRange(100) < 20)
			sound = 75;
		break;
	}
	if (sound != SFX_NONE) {
		int16_t volume;
		if (MusicDevice == MUSIC_DEVICE_MT32) {
			volume = Mt32SfxVolumes[sound] - distance;
			if (volume < 10)
				return;
		} else {
			volume = AdlibSfxVolumes[sound] - distance;
			if (volume < 30)
				return;
		}
		PlaySfx(sound, volume, pan);
	}
}

static Stopwatch interval;
static int32_t ready = -1;

void PlayAmbientSounds()
{
	if (PlayedGame() == GAME_BG)
		return BgSound::PlayAmbientSounds();
	if (MusicChangeDue)
		PlayMusic(RequestedMusic);

	/* at most once every six ticks */
	if (ready != -1 && !(ready = Stopwatch_getElapsed(&interval) > 6))
		return;
	if (MusicDevice != 0) {
		if (!InDungeon && (uint8_t)(GameTime.getHour() < 5 || GameTime.getHour() > 20)) {
			if (GenerateRandomIntegerInRange(100) < 20) {
				/* Borland evaluated arguments right to left. */
				int16_t pan = GenerateRandomIntegerInRange(64) + 32;
				PlaySfx(22, GenerateRandomIntegerInRange(100) + 25, pan);
			}
		}
		UpdateContinuousSounds();
		int16_t status = AIL_sequence_status(MusicDriver, MusicSequence);
		if ((status != SEQ_PLAYING && CurrentMusic != MUSIC_NONE) || BackgroundMusicDue) {
			if (MusicResume) {
				PlayMusic(DeferredMusic);
				MusicResume = 1;
			} else {
				PlayMusic(InDungeon ? 42 : 67);
			}
		}
		WaterWheelPlayed = 0;
		MillStonePlayed = 0;
	}
	ready = 0;
	interval.start();
}



static int16_t ClampPan(int16_t pan)
{
	return pan < 0 ? 0 : pan > 127 ? 127 : pan;
}

void PlaySoundAt(uint8_t sound, CellCoord x, CellCoord y)
{
	int16_t dx, volume, dy, pan;

	if (PlayedGame() == GAME_BG)
		return BgSound::PlaySoundAt(sound, x, y);
	if (sound >= SFX_LAST)
		return;
	dx = GetDelta(x, Item_getX(AvatarRef));
	dy = GetDelta(y, Item_getY(AvatarRef));
	if (MusicDevice == MUSIC_DEVICE_MT32) {
		volume = Mt32SfxVolumes[sound] - abs(dx) * 3 - abs(dy) * 3;
		pan = ClampPan(64 - dx * 2);
	} else {
		volume = AdlibSfxVolumes[sound] - abs(dx) * 2 - abs(dy) * 2;
		pan = plat_opl3_enabled() ? ClampPan(64 - dx * 2) : 64;
	}
	if (volume >= 0) {
		PlaySfx(sound, volume, pan);
	}
}

extern "C" void PlaySoundAtItem(uint8_t sound, ItemId object)
{
	int16_t volume = 255, dx, dy, pan = 64;

	if (PlayedGame() == GAME_BG)
		return BgSound::PlaySoundAtItem(sound, object);
	if (sound >= SFX_LAST)
		return;
	if (object.valid()) {
		dx = GetDelta(Item_getX(object), Item_getX(AvatarRef));
		dy = GetDelta(Item_getY(object), Item_getY(AvatarRef));
		if (MusicDevice == MUSIC_DEVICE_MT32) {
			volume = Mt32SfxVolumes[sound] - abs(dx) * 3 - abs(dy) * 3;
			pan = ClampPan(64 - dx * 2);
		} else {
			volume = AdlibSfxVolumes[sound] - abs(dx) * 2 - abs(dy) * 2;
			pan = plat_opl3_enabled() ? ClampPan(64 - dx * 2) : 64;
		}
		if (volume < 0)
			return;
	}
	PlaySfx(sound, volume, pan);
}

extern "C" void ResetSoundsGlobals(void)
{
	WaterWheelPlayed = 0;
	MillStonePlayed = 0;
	QuietWeapons = 1;
	AnimationPhase = 0;
	memset(ContinuousSoundRequest, 0, sizeof ContinuousSoundRequest);
	memset(ContinuousSoundVolume, 0, sizeof ContinuousSoundVolume);
	memset(UnusedContinuousSound, 0, sizeof UnusedContinuousSound);
	memset(&interval, 0, sizeof interval);
	ready = -1;
}

extern "C" void ConstructSoundsGlobals(void)
{
	new (&interval) Stopwatch();
}
