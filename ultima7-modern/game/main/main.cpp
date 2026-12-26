/* Serpent Isle SI.EXE, resident segment 21 (file offsets 0x01383c to 0x013abf, 643 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "plat.h"
#include "iteminfo.h"
#include "objref.h"
#include "u7event.h"
#include "cheat.h"
#include "attack.h"
#include "preload.h"
#include "voice.h"
#include "gtimer.h"
#include "u7point.h"
#include "savegame.h"
#include "actqueue.h"
#include "appts.h"
#include "itable.h"
#include "itemcmd.h"
#include "bitarray.h"
#include "movepath.h"
#include "partymov.h"
#include "speed.h"
#include "camera.h"
#include "barge.h"
#include "mainctrl.h"
#include "colbuf.h"
#include "init.h"
#include "item.h"
#include "u7sound.h"
#include "npcref.h"
#include "debug.h"
#include "rules.h"
#include "worldpal.h"

uint8_t RestartRequested = 0;
uint8_t EndgameRequested = 0;
uint8_t PendingSteps = 0;
uint8_t EndgameQuitRequested = 0;
int16_t TimeAdvanceRate = 0;

void AdvanceTime(void)
{
	int16_t savedRate;
	int16_t i;

	savedRate = GameTime.rate;
	GameTime.rate = TimeAdvanceRate;
	GameTime.tick();
	GameTime.rate = savedRate;
	UpdateNpcSchedules();
	for (i = 0; i < 30; i++) {
		UpdateNPCs(0);
		GameTime.tick();
		RunActionQueue();
		if (SpeechPlaysDuringGame())
			SpeechPlayer.continuePlaying();
	}
	while (SpeechPlaysDuringGame() && SpeechPlayer.isPlaying()) {
		plat_yield();
		SpeechPlayer.continuePlaying();
	}
	TimeAdvanceRate = 0;
}

static uint32_t PreviousFrameTime = 0;
static uint16_t FrameTickRemainder = 0;
static uint8_t StepsThisFrame = 0;      /* squares the Avatar walks before the next game frame */

void WaitForFrameTime(void)
{
	uint16_t fps = (uint16_t) plat_setting("frame_limit");
	uint16_t ticks = PLAT_TICKS_PER_SECOND + FrameTickRemainder;
	uint16_t delay = ticks / fps;

	/* Carry fractional ticks so rates like 7 FPS average out on the 60 Hz timer. */
	FrameTickRemainder = ticks % fps;
	while ((uint16_t)(TickCount - PreviousFrameTime) < delay) {
		GameScreen.stepLighting();
		plat_yield();
	}
	PreviousFrameTime = TickCount;
}

/* Ticks into the game frame at which that part of it is over. */
static uint16_t FramePartEnd(uint16_t part, uint16_t parts)
{
	return PLAT_TICKS_PER_SECOND * part / ((uint16_t) plat_setting("frame_limit") * parts);
}

static void WaitForFramePart(uint16_t part, uint16_t parts)
{
	while ((uint16_t)(TickCount - PreviousFrameTime) < FramePartEnd(part, parts)) {
		GameScreen.stepLighting();
		plat_yield();
	}
}

/* The Avatar walks up to three squares a game frame. Shows each one, spread evenly over the frame's
 * time, where the originals showed only the last. */
static void ShowSquareWalked(void)
{
	if (PendingSteps >= StepsThisFrame || TimeAdvanceRate != 0 || !plat_setting("smooth_walking"))
		return;
	WaitForFramePart(StepsThisFrame - PendingSteps, StepsThisFrame);
	DrawWorldStill(&gCamera);
	/* Legs change once a picture. Without this the party slides over the other squares. */
	for (int16_t i = 0; i < PartySize; i++)
		SteppedNPCs.clearBit(Item_getNpcNumber(&PartyMembers[i]));
}

/* A ship, cart or carpet moves four squares a step. Shows the ones before the last, which
 * ShowSquareWalked or the next game frame shows. */
void ShowSquaresSailed(void)
{
	uint16_t steps = StepsThisFrame ? StepsThisFrame : PendingSteps;    /* not set in the first step */
	uint16_t dist = LastBargeMove.dist;

	if (dist == 0 || TimeAdvanceRate != 0 || !plat_setting("smooth_walking"))
		return;
	for (uint16_t i = 1; i < dist; i++) {
		uint16_t part = (steps - PendingSteps) * dist + i;

		/* no time to show this one: it is late, or the next is due in the same tick */
		if ((uint16_t)(TickCount - PreviousFrameTime) > FramePartEnd(part, steps * dist)
			|| FramePartEnd(part, steps * dist) == FramePartEnd(part + 1, steps * dist))
			continue;
		WaitForFramePart(part, steps * dist);
		DrawBargeOnItsWay(&gCamera, dist - i);
	}
}

void RunGameStep(void)
{
	plat_tas_mark(PLAT_TAS_STEP);
	FlushKeyboard();
	SetPointerZ(Item_getZ(&AvatarRef));
	if (ShowAvatarLocation)
		ConsolePrintAt(1, 1, "L=(%x,%x,%x)", (int16_t) Item_getX(AvatarRef),
			(int16_t) Item_getY(AvatarRef), Item_getZ(&AvatarRef));
	if (SpeechPlaysDuringGame())
		SpeechPlayer.continuePlaying();
	AutorouteActive = ContinueAutoroute();
	UpdatePartyFollow();
	if (GameTime.onTheHour() || !PendingSteps)
		UpdateNPCStatus();
	RunActionQueue();
	UpdateNPCs(PendingSteps > 0);
	if (!PendingSteps && TimeAdvanceRate == 0) {
		WaitForFrame();
		if (FrameRateShown)
			MeasureFrameRate();
		WaitForFrameTime();
		DrawWorld(&gCamera);
	} else if (PendingSteps)
		ShowSquareWalked();
	GameTime.tick();
	if (TimeAdvanceRate == 0) {
		uint8_t fresh = PendingSteps == 0;

		if (fresh)
			StepsThisFrame = 0;
		PollAndProcessKey(&PendingSteps);
		if (fresh)
			StepsThisFrame = PendingSteps ? PendingSteps + 1 : 0;
	} else
		AdvanceTime();
	if (MusicChangeDue)
		PlayMusic(RequestedMusic);
}

extern "C" void MainGameLoop(void)
{
	while (!ShouldExitMainGameLoop) {
		AdjustCursorZ(Item_getZ(&AvatarRef) - CursorCenterZ);
		gCamera.setTarget(AvatarRef);
		DrawWorld(&gCamera);
		/* clear the avatar's scripted flag */
		Item_setQualityFlags(&AvatarRef, Item_getQualityFlags(&AvatarRef) & (0xff & ~QUALITY_BUSY));
		RestartRequested = 0;
		EndgameRequested = 0;
		while (!ShouldExitMainGameLoop && !RestartRequested && !EndgameRequested && !EndgameQuitRequested)
			RunGameStep();
		if (RestartRequested) {
			SaveGameArgs();
			SaveGameFiles.deleteGameDirectory();
			QuitToDos();
		}
		if (EndgameRequested)
			EndGame();
		if (EndgameQuitRequested)
			ExitForEndgame();
	}
}

extern "C" void ResetMainGlobals(void)
{
	RestartRequested = 0;
	EndgameRequested = 0;
	PendingSteps = 0;
	EndgameQuitRequested = 0;
	TimeAdvanceRate = 0;
	PreviousFrameTime = 0;
	FrameTickRemainder = 0;
	StepsThisFrame = 0;
}
