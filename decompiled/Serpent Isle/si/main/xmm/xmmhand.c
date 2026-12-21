/* Serpent Isle SI.EXE, resident segment 180 (file offsets 0x03f8f2 to 0x03fa1d, 299 bytes).
 * Borland C++ 2.0 -mm -O -G rebuilds it byte for byte.
 * Folder chosen by subsystem.
 */

/* path: xmmhand.c */
#include <stdio.h>
#include <io.h>
#include "init.h"
#include "xmmblock.h"
#include "xmmhand.h"

unsigned char HasXmmhand(void)
{
	if (access("xmmhand.dat", 0) != 0)
		return 0;
	return 1;
}

/* The caller passes the handle it opened; the handle is read from XMSHandle instead. */
void SaveXmmhand(int handle)
{
	FILE *fp;

	if ((fp = fopen("xmmhand.dat", "wb")) == NULL)
		FatalError(__FILE__, 76);
	if (fwrite(&XMSHandle, sizeof XMSHandle, 1, fp) != 1)
		FatalError(__FILE__, 79);
	fclose(fp);
}

int LoadXmmhand(void)
{
	FILE *fp;
	int handle = 0;

	if ((fp = fopen("xmmhand.dat", "rb")) == NULL)
		FatalError(__FILE__, 90);
	if (fread(&handle, sizeof handle, 1, fp) != 1)
		FatalError(__FILE__, 93);
	fclose(fp);
	if (remove("xmmhand.dat") != 0)
		FatalError(__FILE__, 97);
	return handle;
}

void DeleteXmmhand(void)
{
	if (remove("xmmhand.dat") != 0)
		FatalError(__FILE__, 106);
}
