/* Serpent Isle SI.EXE, resident segment 153 (file offsets 0x03f078 to 0x03f153, 219 bytes).
 * Borland C++ 2.0 -mm -O -G rebuilds it byte for byte.
 * Folder chosen by subsystem.
 */

/* path: freexmm.c */
#include "init.h"
#include "xmmblock.h"
#include "xmmhand.h"
#include "xmminit.h"
#include "freexmm.h"

void FreeXMM(void)
{
	if (LeaveFlatMode())
		FatalError(__FILE__, 91);
	switch (ExtendedMemoryMethod) {
	case XMM_METHOD_XMS:
		if (XMSPresent)
			FreeXMSBlock();
		break;
	case XMM_METHOD_UNUSED:
		FatalError(__FILE__, 104);
	case XMM_METHOD_INT15:
		ReleaseExtendedMemory();
		break;
	default:
		FatalError(__FILE__, 112);
		break;
	}
}

void ReleaseExtendedMemory(void)
{
	UnhookInt15();
	SetA20Gate(0);
}

void FreeXMSBlock(void)
{
	if (UnlockXMS() == 0)
		FatalError(__FILE__, 180);
	if (FreeXMS() == 0)
		FatalError(__FILE__, 185);
	if (DisableA20Global() == 0)
		FatalError(__FILE__, 191);
	DeleteXmmhand();
}

int ShutdownXMM(void)
{
	FreeXMM();
	return 0;
}
