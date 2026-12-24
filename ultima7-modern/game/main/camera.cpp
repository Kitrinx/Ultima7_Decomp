/* Serpent Isle SI.EXE, resident segment 7 (file offsets 0x00e33c to 0x00ec3d, 2305 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include <new>
#include "plat.h"
#include "arena.h"
#include "objref.h"
#include "lowlevel.h"
#include "coord.h"
#include "collide.h"
#include "crawpal.h"
#include "u7manage.h"
#include "redscrn.h"
#include "mapview.h"
#include "gtimer.h"
#include "sprite.h"
#include "weather.h"
#include "bltshape.h"
#include "bogus.h"
#include "collgrid.h"
#include "combat.h"
#include "itemcmd.h"
#include "sysusage.h"
#include "vidmode.h"
#include "mouse.h"
#include "actqueue.h"
#include "cheat.h"
#include "item.h"
#include "npcref.h"
#include "u7npc.h"
#include "itemovr2.h"
#include "preload.h"
#include "u7point.h"
#include "u7event.h"
#include "palfade.h"
#include "uccomm5.h"
#include "camera.h"
#include "worldpal.h"
#include "barge.h"

/* A flat copy of the screen view: RemapView takes it by value, pushed word by word. */
struct View {
	int16_t id;
	int32_t pixels;
	int16_t left, top, right, bottom;
	View();
};

Camera gCamera;
extern View Viewport;
extern "C" View ScreenView;
extern "C" void FillRectangle(View *view, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int8_t color);

WorldView MainWorldView;
int8_t FirstFramePending = 1;
int8_t CopyingFrame;

void DrawCeilingMask(void)
{
	int16_t top, right, bottom, left;
	int16_t half = CeilingZ / 2;
	WorldToCollisionCell(MainWorldView.centerX - ViewHalfWidth() + half, MainWorldView.centerY - 12 + half, &left, &top, 0);
	WorldToCollisionCell(MainWorldView.centerX + ViewHalfWidth() + half, MainWorldView.centerY - 12 + half + 25,
		&right, &bottom, 0);
	int16_t py;
	int16_t shift = ++CeilingZ * 2;
	uint32_t mask = shift < 32 ? (UINT32_C(1) << shift) : 0;
	CeilingZ--;
	int16_t origin = (CeilingZ & 1) * 4 - 4;
	int16_t start;
	int16_t x, px;
	right++;
	bottom++;
	for (py = origin; top < bottom; top++, py += 8) {
		px = origin;
		x = left;
		while (x < right) {
			while (x < right && (GetCollisionCell(top, x) & mask)) {
				x++;
				px += 8;
			}
			if (x < right) {
				start = px;
				while (x < right && !(GetCollisionCell(top, x) & mask)) {
					x++;
					px += 8;
				}
				switch (InDungeon) {
				case 2:
					FillRectangle(&Viewport, start, py, px + 7, py + 7, 73);
					break;
				case 3:
					break;
				default:
					FillRectangle(&Viewport, start, py, px + 7, py + 7, 0);
					break;
				}
			}
		}
	}
}

void BlackenScreenSides(View *view)
{
	int16_t shift = ScreenShift();

	if (shift > 0) {
		FillRectangle(view, 0, 0, shift - 1, 199, 0);
		FillRectangle(view, shift + 320, 0, ScreenWidth - 1, 199, 0);
	}
}

/* Pictures between two game frames are timed by the caller, not by the screen refresh. */
static void ShowFrame(uint8_t still = 0)
{
	if (RemoteViewActive != 0) {
		BlackenScreenSides(&Viewport);
		ShapeManager_draw(&gShapeManager, &Viewport, 159 + ScreenShift(), 99, 1034, 0, 0, 0);
	}
	CursorTracking = 0;
	DrawCursorInto(&Viewport);
	if (!still)
		plat_video_wait_retrace();
	CopyingFrame = 1;
	CopyScreen(GetRowAddress(0, Viewport.pixels), GetRowAddress(0, ScreenView.pixels));
	if (!PlayerActionSuspended && GameScreen.fading == 0) {
		if (GameScreen.pal->changed() != 0)
			GameScreen.pal->apply(GameScreen.paletteMode);
		else
			SetPaletteRange(GameScreen.pal->colors, GameScreen.pal->order, 224, 31);
	}
	plat_video_present(ScreenPixels());
	CopyingFrame = 0;
	EraseCursorFrom(&Viewport);
	ShowCursor();
	CursorTracking = 1;
}

void CopyFrameBuffer(void)
{
	ShowFrame();
	ClearSteppedNPCs();
}

void FinishFrame(int8_t advance)
{
	AdvanceWeather(advance);
	UpdateSprites(advance, gSpriteManager.sprites, gSpriteManager.capacity);
	if (advance != 0) {
		if (EarthquakeCount != 0)
			ShakeScreenForQuake();
		if (!PlayerActionSuspended && FirstFramePending == 0)
			GameScreen.update();
	}
	if (FirstFramePending == 1) {
		FirstFramePending = 0;
		RedScreenPicture.hide();
		LogMemoryUsage(GetGameText(3, 215));
		SetCursorTarget(&ScreenView);
		LogMemoryUsage(GetGameText(3, 216));
		CursorTracking = 0;
		SelectMouseCursor(!IsAvatarInCombat() ? 8 : 32);
		CursorTracking = 1;
	}
	CopyFrameBuffer();
}

void Camera::setOverlay(uint8_t enabled) { drawOverlay = enabled; }
Coord Camera::getCenterX() { return MainWorldView.centerX; }
Coord Camera::getCenterY() { return MainWorldView.centerY; }

int16_t IsWorldPosOnScreen(Coord a, Coord b)
{
	Coord x, y;
	int16_t dx, dy;
	x.value = a.value;
	dx = CompareWorldCoords(&MainWorldView.centerX, &x);
	if ((dx < 0 ? -dx : dx) <= 20) {
		y.value = b.value;
		dy = CompareWorldCoords(&MainWorldView.centerY, &y);
		if ((dy < 0 ? -dy : dy) <= 12)
			return 1;
	}
	return 0;
}

int16_t Camera::isOnScreen(Coord x, Coord y) { return IsWorldPosOnScreen(x, y); }

/* As IsWorldPosOnScreen, over the whole view however wide. */
int16_t IsWorldPosInView(Coord a, Coord b)
{
	Coord x = a, y = b;
	int16_t dx = CompareWorldCoords(&MainWorldView.centerX, &x);
	int16_t dy = CompareWorldCoords(&MainWorldView.centerY, &y);

	return GetMagnitude(dx) <= ViewHalfWidth() && GetMagnitude(dy) <= 12;
}

int16_t IsOutOfSight(Coord x1, Coord y1, int16_t z1, Coord x2, Coord y2, int16_t z2, int16_t distance)
{
	Coord x = x2;
	int16_t reach = ViewHalfWidth() + distance - 20;

	if (GetDistance(x1, y1, z1, x2, y2, z2) < distance)
		return 0;
	if (reach <= distance)
		return 1;
	return GetMagnitude(CompareWorldCoords(&x1, &x)) >= reach || GetDistance(x2, y1, z1, x2, y2, z2) >= distance;
}

void Camera::toWorldCoords(int16_t x, int16_t y, Coord *outX, Coord *outY)
{
	*outX = x;
	*outY = y;
}

void Camera::moveTo(Coord x, Coord y)
{
	if (!locked)
		MainWorldView.setCenter(x, y);
}

void Camera::moveToItem(Coord x, Coord y, ItemId item)
{
	UpdateCeiling(item);
	moveTo(x, y);
}

void Camera::beginFrame(uint8_t still)
{
	MainWorldView.paint(still);
	if (InDungeon && RemoteViewActive == 0)
		DrawCeilingMask();
	if (drawOverlay)
		RemapView(Viewport, gShapeManager.translations + 512);
}

void Camera::render()
{
	int16_t screenX, screenY;
	objref item;
	Coord x, y;
	int16_t npcNum;

	beginFrame();
	FinishFrame(GameTime.running());
	if (ShowNpcNumbers) {
		for (npcNum = 0; npcNum < NPC_COUNT; npcNum++) {
			GetNpcIbo(&item, npcNum);
			x = MainWorldView.centerX + 19 - Item_getX(item);
			y = MainWorldView.centerY + 12 - Item_getY(item);
			screenX = x.value;
			screenY = y.value;
			if (item.valid() && screenX >= 0 && screenX <= 39
				&& screenY >= 0 && screenY <= 24)
				ConsolePrintAt(40 - screenX, 25 - screenY, "%d", Item_getNpcNumber(&item));
		}
	}
	if (QueueToggle)
		DumpActionQueue();
	if (waitForKey)
		while (!KeyPressed())
			plat_yield();
}

void Camera_drawAt(Camera *self, CellCoord x, CellCoord y, uint8_t z)
{
	uint8_t saved;
	saved = CeilingZ;
	CeilingZ = z;
	self->moveTo(x, y);
	self->render();
	CeilingZ = saved;
}

void Camera_drawAt(Camera *self, Coord x, Coord y, ItemId item)
{
	self->moveToItem(x, y, item);
	self->render();
}

void DrawWorld(Camera *self)
{
	Camera_drawAt(self, Item_getX(self->target), Item_getY(self->target), (ItemId) self->target);
}

static void DrawStillAt(Camera *self, int16_t behindX, int16_t behindY)
{
	self->moveToItem(Item_getX(self->target) - behindX, Item_getY(self->target) - behindY,
		(ItemId) self->target);
	self->beginFrame(1);
	DrawWeatherStill();
	DrawSpritesStill(gSpriteManager.sprites, gSpriteManager.capacity);
	ShowFrame(1);
}

/* Shows the world as it is now, moving nothing on: for squares walked between two game frames. */
void DrawWorldStill(Camera *self)
{
	DrawStillAt(self, 0, 0);
}

/* A barge moves several squares at once. Shows it squaresLeft short of where it now is. */
void DrawBargeOnItsWay(Camera *self, int16_t squaresLeft)
{
	uint8_t animationDue = BargeAnimationDue;

	LastBargeMove.behindX = LastBargeMove.stepX * squaresLeft;
	LastBargeMove.behindY = LastBargeMove.stepY * squaresLeft;
	DrawStillAt(self, LastBargeMove.behindX, LastBargeMove.behindY);
	LastBargeMove.behindX = LastBargeMove.behindY = 0;
	self->moveToItem(Item_getX(self->target), Item_getY(self->target), (ItemId) self->target);
	BargeAnimationDue = animationDue;
}

void Camera::setTarget(objref item) { target = item; }

void InitCamera(int16_t) {}

void InitChunkCache(void)
{
	int16_t i;
	for (i = 0; i < 128; i++) {
		MainWorldView.cache.id[i] = -1;
		MainWorldView.cache.age[i] = i;
	}
}

void InitMap(void)
{
	MainWorldView.renderer.shapes = &gShapeManager;
	MainWorldView.renderer.savedState[0] |= 4;
	InitItemManager(&MainWorldView);
}

void CenterOnAvatar(void)
{
	MainWorldView.setCenter(Item_getX(AvatarRef), Item_getY(AvatarRef));
	UpdateCeiling((ItemId) AvatarRef);
	MainWorldView.setCenter(Item_getX(AvatarRef), Item_getY(AvatarRef));
}

extern "C" void ResetCameraGlobals(void)
{
	memset((void *)&gCamera, 0, sizeof(gCamera));
	memset((void *)&MainWorldView, 0, sizeof(MainWorldView));
	FirstFramePending = 1;
	CopyingFrame = 0;
}

extern "C" void ConstructCameraGlobals(void)
{
	new (&gCamera) Camera();
	new (&MainWorldView) WorldView();
}
