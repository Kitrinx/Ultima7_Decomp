#ifndef SPRITE_H
#define SPRITE_H

#include "coord.h"
#include "objref.h"
#include "text.h"

struct Rect;

/* One bark, effect or projectile: drawn at a world spot, or offset from an item. */
struct Bark {
	int16_t shape;
	uint8_t mode;
	int16_t lifetime, textHeight, xOffset, yOffset, item;
	uint8_t frame;
	Coord x, y;
	int16_t dx, dy;
	uint8_t flags;
	Bark() { shape = -1; }
	uint8_t active() { return shape != -1; }
	uint8_t isText() { return textHeight != 0; }
	uint8_t hasItem() { return item != 0; }
	void offset(int16_t x, int16_t y) { xOffset = x; yOffset = y; }
};

/* The table of on-screen sprites: barks, effects and projectiles. */
struct SpriteManager {
	Bark *sprites;
	uint8_t capacity;
	SpriteManager() { sprites = 0; }
};
extern SpriteManager gSpriteManager;
extern uint8_t ItemSpritesChanged;

void SpriteManager_init(SpriteManager *pool, int16_t capacity);
int16_t SpriteManager_findFreeSprite(SpriteManager *pool);
int16_t SpriteManager_findSpriteForItem(SpriteManager *pool, int16_t item, uint8_t mode);
uint8_t SpriteManager_clearOverlaps(SpriteManager *pool, int16_t shape, Rect *bounds);
int16_t SpriteManager_barkOnItem(SpriteManager *pool, int16_t item, char *text, uint8_t mode, int16_t lifetime,
	uint8_t force);
int16_t SpriteManager_barkAtCoords(SpriteManager *pool, Coord x, Coord y, char *text, int16_t lifetime);
int16_t SpriteManager_playEdgeSprite(SpriteManager *pool, uint8_t direction, int16_t speed, int16_t shape,
	uint8_t frame, int16_t lifetime, uint8_t mode);
int16_t SpriteManager_playSprite(SpriteManager *pool, CellCoord x, CellCoord y, int16_t dx, int16_t dy, int16_t shape,
	uint8_t frame, int16_t lifetime, uint8_t mode);
int16_t SpriteManager_playSpriteForItem(SpriteManager *pool, int16_t item, int16_t x, int16_t y, int16_t dx, int16_t dy, int16_t shape,
	uint8_t frame, int16_t lifetime, uint8_t mode);
void SpriteManager_stopItemSprites(SpriteManager *pool, int16_t item, uint8_t textOnly);
void SpriteManager_stopSprite(SpriteManager *pool, int16_t index);
void UpdateSprites(int8_t advance, Bark *sprites, int16_t count);
void DrawSpritesStill(Bark *sprites, int16_t count);

void ClearAllBarks(int16_t item);
void BarkAfterSaving();
void Sprite_getScreenPos(Bark *, int16_t *, int16_t *);
int8_t DoRectsOverlap(struct Rect *a, struct Rect *b);
void Sprite_clear(Bark *s);
void Sprite_getBounds(Bark *s, Rect *bounds);
int16_t Sprite_renderText(Bark *s, char *text);
int16_t Sprite_initBark(Bark *s, int16_t item, char *text, uint8_t mode, int16_t lifetime);
int16_t Sprite_initItemEffect(Bark *s, int16_t item, int16_t x, int16_t y, int16_t dx, int16_t dy, int16_t shape, uint8_t frame,
	uint8_t mode, int16_t lifetime);
void Sprite_initBarkAt(Bark *s, Coord x, Coord y, char *text, int16_t lifetime);
int16_t Sprite_initEffect(Bark *s, Coord x, Coord y, int16_t shape, uint8_t frame, int16_t lifetime);
int16_t Sprite_initProjectile(Bark *s, Coord x, Coord y, int16_t dx, int16_t dy, int16_t shape, uint8_t frame);
int16_t Sprite_initMovingEffect(Bark *s, Coord x, Coord y, int16_t dx, int16_t dy, int16_t shape, uint8_t frame,
	int16_t lifetime, uint8_t mode);
void Sprite_free(Bark *s);
int16_t Sprite_getScreenX(Bark *s);
int16_t Sprite_getScreenY(Bark *s);
void Sprite_move(Bark *s);
void Sprite_update(Bark *s, int8_t advance);
extern uint8_t SpellCastCounts[72];
extern uint8_t SpriteAdvanceToggle;

/* An NPC says a line of the game text above its head. */
inline void BarkLine(objref *who, int16_t line, int8_t mode = 0)
{
	SpriteManager_barkOnItem(&gSpriteManager, *who, GetGameText(1, line), mode, 15, 0);
}

#endif
