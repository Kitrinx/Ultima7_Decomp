/* Black Gate U7.EXE, resident segment 158 (file offsets 0x03f700 to 0x03f779, 121 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Folder inferred from compiler flags and link order.
 */

#include "lowlevel.h"
#include "view.h"
#include "u7manage.h"

/* The height of the shape's tallest frame. */
int far GetMaxFrameHeight(long shape, int flags)
{
	int count;
	int max;
	int height;
	int i;

	max = 0;
	Rect bounds;
	count = GetShapeFrameCount(shape, flags);
	for (i = 0; i < count; i++) {
		GetFrameBounds(&bounds, 0, 0, shape, i, flags);
		height = bounds.y1 - bounds.y0 + 1;
		if (height > max)
			max = height;
	}
	return max;
}
