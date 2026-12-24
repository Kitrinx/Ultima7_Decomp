/* Serpent Isle SI.EXE, resident segment 44 (file offsets 0x01dffa to 0x020838, 10302 bytes).
 * Borland C++ 2.0 -mm -O -G -P rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "objref.h"
#include "itemrec.h"
#include "iteminfo.h"
#include "u7ibuf.h"
#include "usehook.h"
#include "type.h"
#include "coord.h"
#include "mapview.h"
#include "sortitem.h"
#include "search.h"
#include "collide.h"
#include "barge.h"
#include "rules.h"
#include "typelist.h"

#define IS_CLASS(record, n) ((uint8_t)(ShapeInfo((record).type())->typeClass == (n)))
#define IS_NPC(type) ((uint8_t)((ItemTypeClassFlags[ShapeInfo(type)->typeClass] & CLASS_NPC) != 0))
#define BARGE(extra) ((BargeInfo *)ItemAt((extra)))

/* A barge's extra record: its size in cells and the direction it faces. */
struct BargeInfo {
	uint8_t width, height, unusedField1, facing;
};

uint8_t BargeAnimationDue = 1;
BargeMovement LastBargeMove;

bool IsOnMovedBarge(int16_t handle)
{
	for (int16_t i = 0; i < LastBargeMove.count; i++)
		if (LastBargeMove.items[i] == handle)
			return true;
	return false;
}

extern Coord Item_getX(objref &);
extern Coord Item_getY(objref &);
extern uint8_t PlaceItem(objref *, Loc, Loc, int16_t);
extern uint8_t GetItemBeingDragged(objref *ref);
extern uint8_t Item_detach(objref *ref);
extern void Item_setFrame(objref *, int16_t);
extern void Item_setZ(objref *, int16_t);
extern uint8_t Item_move(objref *, CellCoord, CellCoord);
extern uint8_t Item_move(objref *, Loc, Loc, int16_t);

TypeFrame RotateShapeQuarter(TypeFrame);
TypeFrame RotateShapeHalf(TypeFrame);
TypeFrame RotateShapeBack(TypeFrame);

inline uint8_t HasTypeClass(objref &object) { return !IS_CLASS(object, TYPE_CLASS_NONE); }

inline int8_t FindArea(AreaSearch *items, Loc x1, Loc y1, Loc x2, Loc y2, int16_t flags, int16_t type, int8_t quality, int16_t frame)
{
	return FindItemInArea(items, x1, y1, x2, y2, flags, type, quality, frame);
}

inline int8_t FindArea(AreaSearch *items, Loc x1, Loc y1, Loc x2, Loc y2, int16_t flags, int16_t type, int8_t quality, int16_t frame,
	uint16_t minZ, uint16_t maxZ)
{
	return FindItemInArea(items, x1, y1, x2, y2, flags, type, quality, frame, minZ, maxZ);
}

inline uint8_t IsOnWater(objref &item)
{
	return (uint8_t)ShapeInfo(TypeFrame(TerrainCell(Item_getY(item) - CellWindowY,
		Item_getX(item) - ResidentX)).type())->water ? 1 : 0;
}

uint8_t Barge_getWidth(objref &barge)
{
	uint8_t width = 0;
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		width = BARGE(extra)->width;
	}
	return width;
}

void Barge_setWidth(objref &barge, int8_t width)
{
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		BARGE(extra)->width = width;
	}
}

uint8_t Barge_getHeight(objref &barge)
{
	uint8_t height = 0;
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		height = BARGE(extra)->height;
	}
	return height;
}

void Barge_setHeight(objref &barge, int8_t height)
{
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		BARGE(extra)->height = height;
	}
}

uint8_t Barge_getDir(objref &barge)
{
	uint8_t facing = 0;
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		facing = BARGE(extra)->facing;
	}
	return facing;
}

void Barge_setDir(objref &barge, int8_t facing)
{
	int16_t extra;

	if (IS_CLASS(barge, TYPE_CLASS_BARGE)) {
		extra = barge.ptr()->data.extra;
		BARGE(extra)->facing = facing;
	}
}

/* Can the barge move dist cells towards dir? */
int8_t Barge_canMove(objref &barge, uint8_t dir, int16_t dist)
{
	Coord x0, y0, x1, y1;

	x1 = Item_getX(barge);
	y1 = Item_getY(barge);
	x0 = Coord(x1.value - Barge_getWidth(barge) + 1);
	y0 = Coord(y1.value - Barge_getHeight(barge) + 1);
	switch (dir) {
	case 0:
		y1 = y0 - 1;
		y0 -= dist;
		break;
	case 2:
		x0 = x1 + 1;
		x1 += dist;
		break;
	case 4:
		y0 = y1 + 1;
		y1 += dist;
		break;
	case 6:
		x1 = x0 - 1;
		x0 -= dist;
		break;
	case 1:
		if (!Barge_isStripFree(barge, x0 + dist, y0 - dist,
				x1 + dist, y0 - 1))
			return 0;
		x0 = x1 + 1;
		x1 += dist;
		y1 -= dist;
		break;
	case 3:
		if (!Barge_isStripFree(barge, x0 + dist, y1 + 1,
				x1 + dist, y1 + dist))
			return 0;
		x0 = x1 + 1;
		y0 += dist;
		x1 += dist;
		break;
	case 7:
		if (!Barge_isStripFree(barge, x0 - dist, y0 - dist,
				x1 - dist, y0 - 1))
			return 0;
		x1 = x0 - 1;
		x0 -= dist;
		y1 -= dist;
		break;
	case 5:
		if (!Barge_isStripFree(barge, x0 - dist, y1 + 1,
				x1 - dist, y1 + dist))
			return 0;
		x1 = x0 - 1;
		x0 -= dist;
		y0 += dist;
		break;
	}
	return Barge_isStripFree(barge, x0, y0, x1, y1);
}

/* Moves the barge and everything standing on it dist cells towards dir. */
int8_t Barge_move(objref &barge, uint8_t dir, int16_t dist)
{
	objref cur;
	int16_t i, count;
	uint16_t z;
	int16_t dx, dy;
	Coord x1, y1, x2, y2;
	uint16_t type, frame;
	AreaSearch items;

	x2 = Item_getX(barge);
	y2 = Item_getY(barge);
	x1 = Coord(x2.value - Barge_getWidth(barge) + 1);
	y1 = Coord(y2.value - Barge_getHeight(barge) + 1);
	z = Item_getZ(&barge);
	if (x1 < ResidentX || x2 >= ResidentX + ResidentWidth
		|| y1 < CellWindowY || y2 >= CellWindowY + CELL_WINDOW)
		return 0;
	dx = DirDeltaX[dir] * dist;
	dy = DirDeltaY[dir] * dist;
	if (x1 + dx < ResidentX || x2 + dx >= ResidentX + ResidentWidth
		|| y1 + dy < CellWindowY || y2 + dy >= CellWindowY + CELL_WINDOW)
		return 0;

	/* Lift everything on the deck off the map. */
	count = 0;
	FindArea(&items, x1, y1, x2, y2, FIND_INCLUDE_INVISIBLE, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (items.found()) {
		cur = items.current;
		type = cur.type();
		if (HasTypeClass(cur)
			&& ((uint8_t)ShapeInfo(type)->solid || (uint8_t)ShapeInfo(type)->bargePart)
			&& Item_getZ(&cur) >= z) {
			count++;
			FindItem(&items);
			Item_detach(&cur);
		} else
			FindItem(&items);
	}

	/* Set each item down at its new position; carts and draft horses also change frame. */
	for (i = 0; i < count; i++) {
		GetItemBeingDragged(&cur);
		if (BargeAnimationDue && AnimatesCarts()) {
			type = cur.type();
			if (type == TYPE_CART_WHEEL) {
				frame = cur.frame();
				if (dir == 4 || dir == 2)
					frame++;
				else
					frame--;
				Item_setFrame(&cur, frame & 3);
			} else if (type == TYPE_DRAFT_HORSE || type == TYPE_CART_WHIPPLETREE) {
				frame = cur.frame();
				Item_setFrame(&cur, (frame + 4) & 0xf);
			}
		}
		if (i < MOVED_ITEMS)
			LastBargeMove.items[i] = cur.off;
		PlaceItem(&cur, Item_getX(cur) + dx, Item_getY(cur) + dy);
	}
	LastBargeMove.count = count < MOVED_ITEMS ? count : MOVED_ITEMS;
	LastBargeMove.stepX = DirDeltaX[dir];
	LastBargeMove.stepY = DirDeltaY[dir];
	/* too much aboard to keep track of: not shown square by square */
	LastBargeMove.dist = count <= MOVED_ITEMS ? dist : 0;
	BargeAnimationDue = 0;
	return Item_move(&barge, x2 + dx, y2 + dy);
}

/* Can the barge turn to face dir? Only quarter and half turns, and only if its sides are both odd or both even. */
int8_t Barge_canTurn(objref &barge, uint8_t dir)
{
	Coord x1, y1, x2, y2, cx, cy, nx1, ny1, nx2, ny2;
	int8_t ok;
	int16_t turn, odd, width, height;

	turn = (dir - Barge_getDir(barge)) & 7;
	if (turn == 0 || turn == 4)
		return 1;
	if (turn & 1)
		return 0;
	width = Barge_getWidth(barge);
	height = Barge_getHeight(barge);
	if ((width & 1) && (height & 1))
		odd = 0;
	else if (!(width & 1) && !(height & 1))
		odd = 1;
	else
		return 0;
	x2 = Item_getX(barge);
	y2 = Item_getY(barge);
	x1 = Coord(x2.value - width + 1);
	y1 = Coord(y2.value - height + 1);
	cx = x1 + (x2 - x1) / 2;
	cy = y1 + (y2 - y1) / 2;
	nx1 = cx + (cy - y2) + odd;
	ny1 = cy + (x1 - cx);
	nx2 = cx + (cy - y1) + odd;
	ny2 = cy + (x2 - cx);
	ok = 1;
	if (nx2 > x2) {
		ok = Barge_isStripFree(barge, x2 + 1, ny1, nx2, ny2);
		if (ok)
			ok = Barge_isStripFree(barge, nx1, ny1, x1 - 1, ny2);
	} else if (nx2 < x2) {
		ok = Barge_isStripFree(barge, nx1, ny1, nx2, y1 - 1);
		if (ok)
			ok = Barge_isStripFree(barge, nx1, y2 + 1, nx2, ny2);
	}
	return ok;
}

/* Turns the barge to face dir, carrying and turning everything on its deck. */
int8_t Barge_turn(objref &barge, uint8_t dir)
{
	int16_t turn;
	objref cur;
	TypeFrame frame;
	uint16_t type;
	int16_t count;
	int16_t width, height;
	uint16_t z;
	Coord x1, y1, x2, y2;
	Coord cx, cy;
	Coord nx1, ny1, nx2, ny2;
	int16_t odd, i;
	AreaSearch items;

	width = Barge_getWidth(barge);
	height = Barge_getHeight(barge);
	if (width == height)
		return 0;
	if (width & 1 && height & 1)
		odd = 0;
	else if (!(width & 1) && !(height & 1))
		odd = 1;
	else
		return 0;
	x2 = Item_getX(barge);
	y2 = Item_getY(barge);
	x1 = Coord(x2.value - width + 1);
	y1 = Coord(y2.value - height + 1);
	z = Item_getZ(&barge);
	cx = x1 + (x2 - x1) / 2;
	cy = y1 + (y2 - y1) / 2;

	/* The deck's corners once turned about its centre. */
	turn = (dir - Barge_getDir(barge)) & 7;
	switch (turn) {
	case 0:
		return 1;
	case 2:
	case 6:
		nx1 = cx + (cy - y2) + odd;
		ny1 = cy + (x1 - cx);
		nx2 = cx + (cy - y1) + odd;
		ny2 = cy + (x2 - cx);
		break;
	case 4:
		nx1 = cx + (cx - x2) + odd;
		ny1 = cy + (cy - y2) + odd;
		nx2 = cx + (cx - x1) + odd;
		ny2 = cy + (cy - y1) + odd;
		break;
	}
	if (x1 < ResidentX || x2 >= ResidentX + ResidentWidth
		|| y1 < CellWindowY || y2 >= CellWindowY + CELL_WINDOW)
		return 0;
	if (nx1 < ResidentX || nx2 >= ResidentX + ResidentWidth
		|| ny1 < CellWindowY || ny2 >= CellWindowY + CELL_WINDOW)
		return 0;

	/* Lift everything on the deck off the map. */
	count = 0;
	FindArea(&items, x1, y1, x2, y2, FIND_INCLUDE_INVISIBLE, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (items.found()) {
		cur = items.current;
		type = cur.type();
		if (HasTypeClass(cur)
			&& ((uint8_t)ShapeInfo(type)->solid || (uint8_t)ShapeInfo(type)->bargePart)
			&& Item_getZ(&cur) >= z) {
			count++;
			FindItem(&items);
			Item_detach(&cur);
		} else
			FindItem(&items);
	}

	/* Put it back down turned, each piece on its new square. */
	switch (turn) {
	case 2:
		for (i = 0; i < count; i++) {
			GetItemBeingDragged(&cur);
			frame = Item_typeFrame(cur);
			Item_setTypeFrame(cur, RotateShapeQuarter(frame));
			PlaceItem(&cur, cx + (cy - Item_getY(cur) + GetFootprintY(frame)) + odd,
				cy + (Item_getX(cur) - cx));
		}
		Barge_setWidth(barge, height);
		Barge_setHeight(barge, width);
		break;
	case 4:
		for (i = 0; i < count; i++) {
			GetItemBeingDragged(&cur);
			frame = Item_typeFrame(cur);
			Item_setTypeFrame(cur, RotateShapeHalf(frame));
			PlaceItem(&cur, cx + (cx - Item_getX(cur) + GetFootprintX(frame)) + odd,
				cy + (cy - Item_getY(cur) + GetFootprintY(frame)) + odd);
		}
		break;
	case 6:
		for (i = 0; i < count; i++) {
			GetItemBeingDragged(&cur);
			frame = Item_typeFrame(cur);
			Item_setTypeFrame(cur, RotateShapeBack(frame));
			PlaceItem(&cur, cx + (Item_getY(cur) - cy),
				cy + (cx - Item_getX(cur) + GetFootprintX(frame)) + odd);
		}
		Barge_setWidth(barge, height);
		Barge_setHeight(barge, width);
		break;
	}
	Barge_setDir(barge, dir);
	return Item_move(&barge, nx2, ny2);
}

/* Is the strip x1..x2, y1..y2 free for the barge: nothing in the way, and the right terrain under a boat or cart? */
uint8_t Barge_isStripFree(objref &barge, Coord x1, Coord y1, Coord x2, Coord y2)
{
	int16_t width, height, z, mode;

	width = x2 - x1 + 1;
	height = y2 - y1 + 1;
	z = Item_getZ(&barge);
	if (IsBoxBlockedAt(x2, y2, z, width, height, 15))
		return 0;
	if (z != 0) {
		mode = 2;
		return 1;
	}
	return Barge_checkTerrain(barge, x1, y1, x2, y2, (mode = IsOnWater(barge), mode));
}

/* Checks the terrain under a strip: mode 0 wants no solid ground, mode 1 wants water everywhere. */
uint8_t Barge_checkTerrain(objref &barge, Coord x1, Coord y1, Coord x2, Coord y2, int16_t mode)
{
	int16_t i, j, width, height;
	int16_t col, row;

	width = x2 - x1 + 1;
	height = y2 - y1 + 1;
	row = y2 - CellWindowY;
	for (j = 0; j < height; j++) {
		col = x2 - ResidentX;
		for (i = 0; i < width; i++) {
			if (col < 0 || row < 0
				|| mode == 0 && (uint8_t)ShapeInfo(TypeFrame(TerrainCell(row, col)).type())->solid
				|| mode == 1 && !(uint8_t)ShapeInfo(TypeFrame(TerrainCell(row, col)).type())->water)
				return 0;
			col--;
		}
		row--;
	}
	return 1;
}

/* Raises the barge one level, with everything on its deck. */
int8_t Barge_rise(objref &barge)
{
	AreaSearch items;
	objref object;
	uint16_t type, z;
	int16_t rise;
	Coord x1, y1, x2, y2;
	int16_t i, count;

	x2 = Item_getX(barge);
	y2 = Item_getY(barge);
	x1 = Coord(x2.value - Barge_getWidth(barge) + 1);
	y1 = Coord(y2.value - Barge_getHeight(barge) + 1);
	z = Item_getZ(&barge);
	count = 0;
	rise = 1;
	FindArea(&items, x1, y1, x2, y2, FIND_INCLUDE_INVISIBLE, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (items.found()) {
		object = items.current;
		type = object.type();
		if ((HasTypeClass(object)
			&& ((uint8_t)ShapeInfo(type)->solid || (uint8_t)ShapeInfo(type)->bargePart)
			&& Item_getZ(&object) >= z && object.type() != TYPE_MOUNTAIN_1)
			|| object.type() == TYPE_LEVER) {
			if ((uint8_t)(Item_getZ(&object) + ShapeInfo(object.type())->height) > 15) {
				rise = 0;
				break;
			}
			count++;
			FindItem(&items);
			Item_detach(&object);
		} else
			FindItem(&items);
	}
	for (i = 0; i < count; i++) {
		GetItemBeingDragged(&object);
		PlaceItem(&object, Item_getX(object), Item_getY(object), Item_getZ(&object) + rise);
	}
	Item_setZ(&barge, Item_getZ(&barge) + rise);
	return rise > 0;
}

/* Lowers the barge one level, with everything on its deck. */
int8_t Barge_descend(objref &barge)
{
	AreaSearch items;
	int16_t width, height;
	uint16_t z;
	Coord x1, y1, x2, y2;
	objref object;
	uint16_t type;
	int16_t i, count;

	width = Barge_getWidth(barge);
	height = Barge_getHeight(barge);
	x2 = Item_getX(barge);
	y2 = Item_getY(barge);
	x1 = Coord(x2.value - width + 1);
	y1 = Coord(y2.value - height + 1);
	z = Item_getZ(&barge);
	if (z == 0)
		return 0;
	if (IsBoxBlockedAt(x2, y2, z - 1, width, height, 1))
		return 0;
	if (z == 1 && !Barge_checkTerrain(barge, x1, y1, x2, y2, 0))
		return 0;
	count = 0;
	FindArea(&items, x1, y1, x2, y2, FIND_INCLUDE_INVISIBLE, FIND_ANY_TYPE, FIND_ANY_QUALITY, FIND_ANY_FRAME);
	while (items.found()) {
		object = items.current;
		type = object.type();
		if ((HasTypeClass(object)
			&& ((uint8_t)ShapeInfo(type)->solid || (uint8_t)ShapeInfo(type)->bargePart)
			&& Item_getZ(&object) >= z && object.type() != TYPE_MOUNTAIN_1)
			|| object.type() == TYPE_LEVER) {
			count++;
			FindItem(&items);
			Item_detach(&object);
		} else
			FindItem(&items);
	}
	for (i = 0; i < count; i++) {
		GetItemBeingDragged(&object);
		PlaceItem(&object, Item_getX(object), Item_getY(object), Item_getZ(&object) - 1);
	}
	Item_setZ(&barge, Item_getZ(&barge) - 1);
	return 1;
}

/* Is the barge free to stand where it is? */
int8_t Barge_isOkayToLand(objref &barge)
{
	AreaSearch items;
	int16_t width, height, z;
	Coord x1, y1, x, y;

	width = Barge_getWidth(barge);
	height = Barge_getHeight(barge);
	x = Item_getX(barge);
	y = Item_getY(barge);
	x1 = Coord(x.value - width + 1);
	y1 = Coord(y.value - height + 1);
	z = Item_getZ(&barge);
	if (IsBoxBlockedAt(x, y, 0, width, height, z))
		return 0;
	if (!Barge_checkTerrain(barge, x1, y1, x, y, 0))
		return 0;
	return 1;
}

/* Finds the barge whose deck covers item, if any. */
objref FindBargeUnder(objref item)
{
	AreaSearch items;
	objref object, barge;
	Coord x, y, left, top;

	x = Item_getX(item);
	y = Item_getY(item);
	barge = 0;
	for (FindArea(&items, x - 20, y - 20, x + 20, y + 20, FIND_INCLUDE_HIDDEN, TYPE_BARGE, FIND_ANY_QUALITY,
		FIND_ANY_FRAME);
		items.current.valid(); FindItem(&items)) {
		object = items.current;
		left = Item_getX(object);
		top = Item_getY(object);
		if (x <= left && y <= top
			&& x >= left - (Barge_getWidth(object) - 1)
			&& y >= top - (Barge_getHeight(object) - 1)) {
			barge = object;
			break;
		}
	}
	return barge;
}

/* Turns a shape a quarter turn one way, as its barge turns. */
TypeFrame RotateShapeQuarter(TypeFrame typeFrame)
{
	uint16_t type = typeFrame.type();

	if (IS_NPC(typeFrame.type()) && !(uint8_t)ShapeInfo(type)->multipart) {
		if (typeFrame.flipped())
			typeFrame.bits &= 0x7fff;
		else {
			typeFrame.setFrame(typeFrame.frame() ^ 0x10);
			typeFrame.bits |= 0x8000;
		}
	} else if (type == TYPE_CHAIR_IMMOBILE) {
		uint16_t frame = typeFrame.frame();
		typeFrame.setFrame((frame & ~3) + ((frame + 1) & 3));
	} else if (typeFrame.flipped()) {
		if ((uint8_t)ShapeInfo(type)->bargePart)
			typeFrame.setFrame(typeFrame.frame() ^ 3);
		typeFrame.bits &= 0x7fff;
	} else {
		if ((uint8_t)ShapeInfo(type)->bargePart)
			typeFrame.setFrame(typeFrame.frame() ^ 1);
		typeFrame.bits |= 0x8000;
	}
	return typeFrame;
}

/* Turns a shape half round. */
TypeFrame RotateShapeHalf(TypeFrame typeFrame)
{
	uint16_t type = typeFrame.type();

	if (IS_NPC(typeFrame.type()) && !(uint8_t)ShapeInfo(type)->multipart)
		typeFrame.setFrame(typeFrame.frame() ^ 0x10);
	else if ((uint8_t)ShapeInfo(type)->bargePart || type == TYPE_CHAIR_IMMOBILE)
		typeFrame.setFrame(typeFrame.frame() ^ 2);
	return typeFrame;
}

/* Turns a shape a quarter turn the other way. */
TypeFrame RotateShapeBack(TypeFrame typeFrame)
{
	uint16_t type = typeFrame.type();

	if (IS_NPC(typeFrame.type()) && !(uint8_t)ShapeInfo(type)->multipart) {
		if (typeFrame.flipped()) {
			typeFrame.setFrame(typeFrame.frame() ^ 0x10);
			typeFrame.bits &= 0x7fff;
		} else
			typeFrame.bits |= 0x8000;
	} else if (typeFrame.type() == TYPE_CHAIR_IMMOBILE) {
		uint16_t frame = typeFrame.frame();
		typeFrame.setFrame((frame & ~3) + ((frame - 1) & 3));
	} else if (typeFrame.flipped()) {
		if ((uint8_t)ShapeInfo(type)->bargePart)
			typeFrame.setFrame(typeFrame.frame() ^ 1);
		typeFrame.bits &= 0x7fff;
	} else {
		if ((uint8_t)ShapeInfo(type)->bargePart)
			typeFrame.setFrame(typeFrame.frame() ^ 3);
		typeFrame.bits |= 0x8000;
	}
	return typeFrame;
}

/* Leaves the current vehicle, running the sails' usecode if it is a ship. */
void LeaveVehicle()
{
	if (CurrentVehicle != 0) {
		if (CurrentVehicle != 1 && objref(CurrentVehicle).type() == TYPE_SAILS)
			RunUsable(1, CurrentVehicle, 0xffff);
		CurrentVehicle = 0;
		ActiveBarge = 0;
	}
}

extern "C" void ResetBargeGlobals(void)
{
	BargeAnimationDue = 1;
	LastBargeMove.dist = 0;
	LastBargeMove.count = 0;
}
