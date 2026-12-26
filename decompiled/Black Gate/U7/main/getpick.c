/* Black Gate U7.EXE, overlay segment 234 (file offsets 0x06c740 to 0x06c8f3, 435 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 * Original folder unknown.
 */

#include "objref.h"
#include "iteminfo.h"
#include "coord.h"
#include "u7manage.h"
#include "u7point.h"
#include "mouse.h"
#include "u7event.h"
#include "bogus.h"
#include "item.h"
#include "target.h"
#include "camera.h"
#include "gumpmgr.h"
#include "getpick.h"

#define CLICKED(s) ((char) (((s).action == MOUSE_CLICK || (s).action == MOUSE_DOUBLE_CLICK) && (s).button == 1))

/* Let the player pick an object, or a spot, with the mouse. */
char far HavePlayerSelect(objref *picked, Coord *px, Coord *py, int *pz)
{
	unsigned char done = 0;
	objref obj;
	int x, y;
	MouseState state;
	unsigned char cursor = CursorBase;

	SelectMouseCursor(2);
	*picked = 0;
	GameInput.enableKeyboardMouse();
	while (!done) {
		UpdateAndCopyMouseState(&state);
		if ((char)(state.action != 0) && !(unsigned char)(state.action == 4)) {
			x = MouseState_getX(&state);
			y = state.y;
			if (GameInput.isGumpMode())
				done = ProcessDialogInput(&state, 1, &obj);
			else if (CLICKED(state)) {
				FindItemAtScreenPoint(&obj, x, y, &MainWorldView, &gShapeManager, 0);
				while (!GameInput.isButtonReleased(1))
					;
				done = 1;
			}
		}
	}
	SelectMouseCursor(cursor);
	if (obj.valid()) {
		*px = Item_getX(obj);
		*py = Item_getY(obj);
		*pz = Item_getZ(&obj);
		*picked = obj;
	} else
		PickWorldCoords(x, y, px, py, pz, 1);
	if (picked->valid())
		return 1;
	return 0;
}
