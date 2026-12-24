/* Serpent Isle SI.EXE, overlay segment 224 (file offsets 0x05e4b0 to 0x05ea6f, 1471 bytes).
 * Borland C++ 2.0 -mm -O -G -P -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include <new>
#include "plat.h"
#include "arena.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lowlevel.h"
#include "dosio.h"
#include "view.h"
#include "u7event.h"
#include "vooalloc.h"
#include "debug.h"
#include "redscrn.h"
#include "systimer.h"
#include "errors.h"
#include "cheat.h"
#include "colbuf.h"
#include "easyfile.h"
#include "random.h"
#include "freexmm.h"
#include "initwp.h"
#include "memfree.h"
#include "routine.h"
#include "sysusage.h"
#include "text.h"
#include "u7point.h"
#include "vidmode.h"
#include "creeper.h"
#include "screen.h"
#include "init.h"
#include "worldpal.h"
#include "gtimer.h"
#include "colorreg.h"
#include "xmminit.h"
#include "savegame.h"
#include "memapi.h"

void InitDebugConsole(void);
void ResetFrameTiming(void);

inline void Release(char *p) { if (p) delete[] p; }

uint8_t GameDisplayMode;
uint16_t _ovrbuffer = 6400;     /* overlay buffer, in paragraphs */
uint16_t _stklen = 6000;
extern const char MonoFontSize[3] = { '6', 'x', '7' };
extern const char MonoFontFileName[] = "MONO.FNT";
extern const char MouseFileName[] = "MOUSE.V00";

View ScreenView;
View Viewport;
VoodooBlock VoodooXmsBlock = { 0 };
MemInfo OriginalFreeMemoryStats;
ScreenPalette GameScreen;
uint8_t ShuttingDown = 0;     /* shut down, or shutting down */
char *EndStatsFileName = "ENDSTATS.DAT";
uint8_t ReportingError = 0;       /* an error is being reported */
extern const char NumberLineFormat[] = "%d\n";
uint8_t PlainErrors = 0;      /* report errors without the apology */

/* undo the start-up, once */
void RestoreSystem(void)
{
	char buf[256];

	if (ShuttingDown == 0) {
		ShuttingDown = 1;
		HideCursor();
		if (HackMoverEnabled) {
			strcpy(buf, WorkString);
			plat_log(SprintfMemoryUsage(&OriginalFreeMemoryStats));
			strcpy(WorkString, buf);
		}
		ShutDownSound();
		SystemTimer.SysTimer::~SysTimer();
		RedScreenPicture.RedScreen::~RedScreen();
		CloseFarHeap(0);
		ShutdownXMM();
	}
}

/* show the error and quit */
void FatalError(char *fmt, ...)
{
	va_list args;
	char message[400];

	if (ShuttingDown == 0) {
		ReportingError = 1;
		if (fmt != WorkString) {
			va_start(args, fmt);
			vsnprintf(WorkString, WorkstringSize, fmt, args);
		}
		message[0] = 0;
		if (!PlainErrors)
			strcat(message, "Sorry, an error has occurred.\nPlease write down the following\ninformation:\n\n");
		sprintf(message + strlen(message), "%-80.80s\n\n", WorkString);
		if (!PlainErrors)
			strcat(message, "Consult your manual.  If the problem\npersists, please call Origin Customer\n"
				"Service. We are sorry for the inconvenience\n");
		RunFatalHook();
		plat_fatal(message);
	}
}

void AssertFail(char *file, int16_t line)
{
	if (ShuttingDown == 0)
		FatalError("@%s, Line %d\n", file, line);
}

void HaltWithMessage(char *file, int16_t line, char *fmt, ...)
{
	va_list args;
	size_t used;

	if (ShuttingDown == 0) {
		ReportingError = 1;
		if (fmt != WorkString) {
			va_start(args, fmt);
			vsnprintf(WorkString, WorkstringSize, fmt, args);
		}
		used = strlen(WorkString);
		snprintf(WorkString + used, WorkstringSize - used, "Halting @%s, Line %d\n", file, line);
		FatalError(WorkString);
	}
}

/* bring up memory, the screen, the mouse and the sound */
extern "C" void InitEnvironment(void)
{
	char *unusedBuffer;
	int16_t i;

	SaveLoadActive = 1;
	InitDebugConsole();
	VoodooXmsBlock.base = OpenExtendedMemory();
	VoodooXmsBlock.free = GetExtendedMemorySize();
	VoodooXmsBlock.unusedFlag = 1;
	VoodooXmsBlock.used = 0;
	if (!VoodooXmsBlock.valid())
		FatalError("No Voodoo!");
	SetDisplayMode(GameDisplayMode);
	FillView(&ScreenView, IdentityColorBytes[0]);
	LogMemoryUsage("Starting Memory");
	StartFarHeap(0);
	GetMemoryInfo(&OriginalFreeMemoryStats);
	SetFatalHook(RestoreSystem);
	LogMemoryUsage("Start Environment");
	unusedBuffer = new char[64];
	LogMemoryUsage("Workstring");
	Release(WorkString);
	WorkstringSize = 300;
	WorkString = new char[WorkstringSize];
	memset(WorkString, -1, 300);
	LogMemoryUsage("vscreen");
	Viewport.clip.x = 0;
	Viewport.clip.y = 0;
	Viewport.clip.x1 = ScreenWidth - 1;
	Viewport.clip.y1 = SCREEN_HEIGHT - 1;
	LogMemoryUsage("vports");
	AllocateDrawBuffer(&Viewport, 0, DRAW_IN_XMS);
	LogMemoryUsage("palette");
	Creeper_loadPalettes((Creeper *) &GameScreen);
	GameScreen.state = PAL_DAY;
	for (i = 0; i < 100; i++)
		GenerateRandomIntegerInRange(i + 1);
	LogMemoryUsage("use index");
	InitUsecodeIndex();
	LogMemoryUsage("mouse1");
	SystemTimer.install();
	LogMemoryUsage("mouse2");
	GameInput.initialize();
	LogMemoryUsage("Sound");
	if (!InitSound())
		ReportError(0xe201);
	ViewportFirstRow = GetRowAddress(0, Viewport.rowTable.get());
	LogMemoryUsage("Text Cache");
	InitTextCache();
	ResetFrameTiming();
	SaveLoadActive = 0;
}

extern "C" void ShutDown(void)
{
	RestoreSystem();
}

void QuitToDos(void)
{
	RestoreSystem();
	plat_exit(3);
}

/* save the date the game ended in ENDSTATS.DAT and quit */
void EndGame(void)
{
	GameDate d;

	GameTime.getDate(&d);
	d.save(BuildPath(StaticPath, EndStatsFileName, 0));
	RestoreSystem();
	plat_exit(4);
}

void ExitForEndgame(void)
{
	RestoreSystem();
	plat_exit(9);
}

extern "C" void ResetInitGlobals(void)
{
	GameDisplayMode = 0;
	_ovrbuffer = 6400;
	_stklen = 6000;
	memset((void *)&ScreenView, 0, sizeof(ScreenView));
	memset((void *)&Viewport, 0, sizeof(Viewport));
	memset(&VoodooXmsBlock, 0, sizeof(VoodooXmsBlock));
	memset((void *)&OriginalFreeMemoryStats, 0, sizeof(OriginalFreeMemoryStats));
	memset((void *)&GameScreen, 0, sizeof(GameScreen));
	ShuttingDown = 0;
	EndStatsFileName = "ENDSTATS.DAT";
	ReportingError = 0;
	PlainErrors = 0;
}

extern "C" void ConstructInitGlobals(void)
{
	new (&ScreenView) View();
	new (&Viewport) View();
	new (&OriginalFreeMemoryStats) MemInfo();
	new (&GameScreen) ScreenPalette();
}
