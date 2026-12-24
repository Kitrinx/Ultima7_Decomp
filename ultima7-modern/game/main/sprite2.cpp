/* Serpent Isle SI.EXE, overlay segment 243 (file offsets 0x069d20 to 0x069e94, 372 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "lowlevel.h"
#include "objref.h"
#include "iteminfo.h"
#include "coord.h"
#include "collide.h"
#include "u7manage.h"
#include "itable.h"
#include "camera.h"
#include "item.h"
#include "mapview.h"
#include "arena.h"
#include "sprite.h"
#include "bltshape.h"
#include "barge.h"

static void Sprite_draw(Bark *s, int16_t x, int16_t y)
{
	if (s->shape != 1026 || (InDungeon == 0 && CeilingZ >= 15))
		ShapeManager_drawInViewport(&gShapeManager, x, y, s->shape, s->frame, s->frame >= 32, 0);
}

void Sprite_update(Bark *s, int8_t advance)
{
	int16_t x, y;
	if (s->active() == 0) {
		return;
	}
	if (s->item != 0 && (int8_t)(GetItemKind(&objref(s->item)) >= LOCATION_CONTAINED)) {
		Sprite_free(s);
		return;
	}
	Sprite_getScreenPos(s, &x, &y);
	if (advance == 0) {
		return;
	}
	Sprite_draw(s, x, y);
	Sprite_move(s);
	switch (s->lifetime) {
	case -1:    /* runs its frames once */
		s->frame++;
		if (s->frame >= ShapeManager_getFrameCount(&gShapeManager, s->shape)) {
			Sprite_free(s);
		}
		break;
	case -3:    /* runs its frames backwards once */
		if (s->frame > 0)
			s->frame--;
		else
			Sprite_free(s);
		break;
	case -2:    /* a projectile: flies until far off screen */
		if (x < -(ScreenWidth - 1) || x > 2 * (ScreenWidth - 1) || y < -319 || y > 638) {
			Sprite_free(s);
		}
		break;
	default:
		if (--s->lifetime <= 0) {
			Sprite_free(s);
		}
	}
}

/* Draws the sprites where they are, without moving them on. */
void DrawSpritesStill(Bark *sprites, int16_t count)
{
	for (; count != 0; count--, sprites++) {
		int16_t x, y;

		if (sprites->active() == 0
			|| (sprites->item != 0 && (int8_t)(GetItemKind(&objref(sprites->item)) >= LOCATION_CONTAINED)))
			continue;
		Sprite_getScreenPos(sprites, &x, &y);
		if (sprites->item != 0 && IsOnMovedBarge(sprites->item)) {
			x -= LastBargeMove.behindX * 8;
			y -= LastBargeMove.behindY * 8;
		}
		Sprite_draw(sprites, x, y);
	}
}

void UpdateSprites(int8_t advance, Bark *sprites, int16_t count)
{
	if (advance) {
		SpriteAdvanceToggle = 0;
	} else if (!SpriteAdvanceToggle) {
		advance = 1;
		SpriteAdvanceToggle = 1;
	}
	for (; count != 0; count--, sprites++) {
		Sprite_update(sprites, advance);
	}
}
