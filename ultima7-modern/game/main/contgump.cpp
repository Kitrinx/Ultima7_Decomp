/* Serpent Isle SI.EXE, overlay segment 329 (file offsets 0x094f10 to 0x095f69, 4185 bytes).
 * Borland C++ 2.0 -mm -O -P -Z -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include "arena.h"
#include <new>
#include "u7manage.h"
#include "item.h"
#include "colbuf.h"
#include "gumpmgr.h"
#include "itable.h"
#include "u7event.h"
#include "oops.h"
#include "bltshape.h"
#include "bogus.h"
#include "cast.h"
#include "itemovr1.h"
#include "nocando.h"
#include "use.h"
#include "type.h"
#include "npcref.h"
#include "rules.h"
#include "typelist.h"

#define TYPE_CLASS(p) (ShapeInfo((p).type())->typeClass)
#define CLASS_FLAGS(p) (ItemTypeClassFlags[TYPE_CLASS(p)])

void *operator new(size_t);
void operator delete(void *);

struct View;

/* each kind of container's close button, from its corner */
const PointOffset CloseButtonOffsets[] = {
	{ 23, 96 },
	{ 23, 52 },
	{ 23, 63 },
	{ 23, 52 },
	{ 23, 44 },
	{ 0, 0 },
	{ 23, 51 },
	{ 23, 35 },
	{ 26, 115 },
	{ 23, 84 },
	{ 23, 36 },
	{ 23, 42 },
};

struct RectangleOffset { int16_t x, y, x1, y1; };
/* each kind of container's contents area, from its corner */
const RectangleOffset ContainerContentAreas[] = {
	{ 69, 26, 92, 60 },
	{ 49, 19, 117, 61 },
	{ 50, 50, 120, 86 },
	{ 44, 40, 118, 79 },
	{ 43, 32, 119, 58 },
	{ 0, 0, 0, 0 },
	{ 52, 18, 139, 51 },
	{ 39, 20, 102, 58 },
	{ 22, 20, 90, 73 },
	{ 31, 11, 120, 91 },
	{ 42, 15, 109, 48 },
	{ 46, 28, 124, 63 },
};

void ContainerGump::initialize()
{
	int16_t x = 0, y = 0;
	int16_t width, height;
	/* containers have the same numbers in either game */
	switch (displayed.type() & 0x3ff) {
	case TYPE_BAG: kind = 1; shape = 1432; break;
	case TYPE_BACKPACK: kind = 3; shape = 1433; break;
	case TYPE_BASKET: kind = 4; shape = 1434; break;
	case TYPE_CRATE: kind = 6; shape = 1424; break;
	case TYPE_HOLLOW_TREE: kind = 0; shape = 1487; break;
	case TYPE_CHEST: kind = 7; shape = 1441; break;
	case TYPE_BARREL: kind = 8; shape = 1431; break;
	case TYPE_SHIPS_HOLD: kind = 9; shape = 1444; break;
	case TYPE_DESK_NS: case TYPE_NIGHTSTAND: case TYPE_DESK_EW: case TYPE_DRAWERS_EW: case TYPE_DRAWERS_NS:
		kind = 10; shape = 1445; break;
	default: kind = 2; shape = 1471; break;
	}
	if (IsGameShape(displayed.type(), GAME_BG, TYPE_UNSEALED_BOX)) {
		kind = 11;
		shape = 1423;
	}
	gShapeManager.getShapeSize(&width, &height, shape);
	bounds.set(0, 0, width, height);
	add(&contents);
	add(&closeButton);
	contents.initialize(displayed, x + ContainerContentAreas[kind].x,
		y + ContainerContentAreas[kind].y, x + ContainerContentAreas[kind].x1,
		y + ContainerContentAreas[kind].y1);
	closeButton.show();
	contents.show();
	int16_t mx = MouseState_getX(GetLastMouseState());
	int16_t my = GetLastMouseState()->y;
	if (mx + width > ScreenWidth - 1) mx = ScreenWidth - 1 - width;
	if (my + height > 199) my = 199 - height;
	moveTo(mx, my);
	Panel::show();
}

uint8_t ContainerGump::handle(MouseState *state)
{
	uint8_t result, hit;
	if (bounds.contains(MouseState_getX(state), state->y)) {
		if ((result = contents.handle(state)) != 0) return result;
		if ((result = closeButton.handle(state)) != 0) {
			switch (result) {
			case BUTTON_CLICKED: return GUMP_CLOSE;
			default: return result;
			}
		}
		hit = gShapeManager.isCursorInBounds(shape, 0, bounds,
			Point(MouseState_getX(state), state->y));
		if (hit != 0) {
			if (state->action == MOUSE_CLICK) return GUMP_MOVE;
			if (state->action == MOUSE_RELEASE) return GUMP_NO_DROP;
		}
	}
	return 0;
}

void ContainerGump::draw(View *target)
{
	if (visible) ShapeManager_draw(&gShapeManager, target, bounds.x, bounds.y, shape, 0, 0, 0);
}

void ContainerGump::moveTo(int16_t x, int16_t y)
{
	bounds.moveTo(x, y);
	closeButton.moveTo(x + CloseButtonOffsets[kind].x, y + CloseButtonOffsets[kind].y);
	contents.moveTo(x + ContainerContentAreas[kind].x, y + ContainerContentAreas[kind].y);
}

uint8_t ContainerGump::accepts(objref moved, int16_t x, int16_t y)
{
	if (!contents.accepts(moved, x - contents.offsetX, y - contents.offsetY)) return 0;
	return 1;
}

objref ContainerGump::selected() { return contents.selectedItem; }

int16_t ContainerGump::dragX() { return contents.offsetX; }

int16_t ContainerGump::dragY() { return contents.offsetY; }

void ContainerGump::setDragX(int16_t n) { contents.offsetX = n; }

void ContainerGump::setDragY(int16_t n) { contents.offsetY = n; }

int16_t ContainerGump::mouseX() { return contents.clickX; }

int16_t ContainerGump::mouseY() { return contents.clickY; }

void ContainerGump::refresh(int8_t force)
{
	if (dirty || force) {
		contents.refresh();
		dirty = 0;
	}
}

uint8_t ContainerGump::findPosition(objref item, int16_t *x, int16_t *y)
{
	ItemNode *node = 0;
	while (List_stepForward(&contents.items, (DoubleLink **)&node)) {
		if (node->object == item) {
			*x = contents.region.x + node->x;
			*y = contents.region.y + node->y;
			return 1;
		}
	}
	return 0;
}

void ItemList::append(objref item, uint8_t x, uint8_t y)
{
	ItemNode *node = new ItemNode;
	if (!node) ReportOutOfNearMemory();
	node->object = item;
	node->x = x;
	node->y = y;
	node->active = 1;
	List_insertAtTail(this, node);
}

void ItemList::prepend(objref item, uint8_t x, uint8_t y)
{
	ItemNode *node = new ItemNode;
	if (!node) ReportOutOfNearMemory();
	node->object = item;
	node->x = x;
	node->y = y;
	node->active = 1;
	List_insertAtHead(this, node);
}

void ItemList::markStale()
{
	ItemNode *node = 0;
	while (List_stepForward(this, (DoubleLink **)&node)) node->active = 0;
}

ItemNode *ItemList::find(objref item)
{
	ItemNode *node = 0;
	while (List_stepBackward(this, (DoubleLink **)&node)) {
		if (node->object == item) break;
	}
	return node;
}

void ItemList::removeStale()
{
	ItemNode *node = 0;
	while (List_stepForward(this, (DoubleLink **)&node)) {
		if (!node->active) {
			List_removeAndDestroy(this, node);
			node = 0;
		}
	}
}

objref ItemGrid::object()
{
	objref empty(0);
	return empty;
}

void ItemGrid::initialize(objref item, uint8_t x, uint8_t y, uint8_t x1, uint8_t y1)
{
	region.set(x, y, x1, y1);
	container = item;
	build(container);
}

void ItemGrid::refresh() { build(container); }

static int16_t column, row, rowHeight, inset;

void ItemGrid::place(objref item, uint8_t *x, uint8_t *y, uint8_t *reset)
{
	int16_t height, width;
	if (*reset) {
		inset = 0;
		column = rowHeight = 0;
		row = 0;
		*reset = 0;
	}
	gShapeManager.getFrameSize(&width, &height, item.type(), item.frame());
	if (width < 0 || height < 0)
		width = height = 0;
	if (region.width() <= width || region.height() <= height) {
		*x = width;
		*y = height;
	} else {
		for (;;) {
			*x = column + width + inset;
			*y = row + height + inset;
			if (region.width() < *x) {
				*x = width;
				row += rowHeight;
				*y = row + height;
				rowHeight = 0;
			}
			if (region.height() >= *y) break;
			row = 0;
			column = 0;
			rowHeight = 0;
			inset += 8;
			if (inset > region.height() || inset > region.width()) inset = 0;
		}
		if (height > rowHeight) rowHeight = height;
	}
	column = *x;
}

void ItemGrid::build(objref item)
{
	uint8_t x, y;
	objref current;
	ItemNode *node = 0;
	uint8_t reset = 1;
	container = item;
	current = GetContainedItem(&container);
	items.markStale();
	List_stepForward(&items, (DoubleLink **)&node);
	while (current.valid()) {
		if (node) {
			if (node->object == current) {
				Item_setQuantity(current, Item_getQuantity(&current), 1);
				node->active = 1;
				place(node->object, &x, &y, &reset);
			} else {
				place(node->object, &x, &y, &reset);
				List_stepForward(&items, (DoubleLink **)&node);
				continue;
			}
			List_stepForward(&items, (DoubleLink **)&node);
		} else {
			place(current, &x, &y, &reset);
			items.append(current, x, y);
		}
		current = current.next();
	}
	items.removeStale();
}

ItemNode *ItemGrid::find(int16_t x, int16_t y)
{
	ItemNode *node = 0;
	while (List_stepBackward(&items, (DoubleLink **)&node)) {
		if (gShapeManager.isCursorInBounds(node->object.type(), node->object.frame(),
			Point(region.x + node->x, region.y + node->y), Point(x, y))) return node;
	}
	return 0;
}

uint8_t ItemGrid::handle(MouseState *state)
{
	ItemNode *node;
	if (region.contains(MouseState_getX(state), state->y)) {
		if (state->action == MOUSE_CLICK || state->action == MOUSE_DOUBLE_CLICK) {
			node = find(MouseState_getX(state), state->y);
			if (node && node->object.valid()) {
				selectedItem = node->object;
				offsetX = MouseState_getX(state) - (region.x + node->x);
				offsetY = state->y - (region.y + node->y);
				if (PickingItem && state->action == MOUSE_CLICK) return GUMP_SELECT_ITEM;
				if (state->action == MOUSE_DOUBLE_CLICK) {
					if (Item_canBeOpened(selectedItem)) return GUMP_OPEN_ITEM;
					return GUMP_USE_ITEM;
				}
				clickX = MouseState_getX(state);
				clickY = state->y;
				if (WaitForClick(*state)) return GUMP_SELECT_ITEM;
				List_removeAndDestroy(&items, node);
				return GUMP_DRAG_ITEM;
			}
		} else if (state->action == MOUSE_RELEASE) return GUMP_DROP_HERE;
	}
	return 0;
}

void ItemGrid::moveTo(int16_t x, int16_t y) { region.moveTo(x, y); }

void ItemGrid::draw(View *target)
{
	ItemNode *node = 0;
	int16_t width, height;
	if (visible) {
		while (List_stepForward(&items, (DoubleLink **)&node)) {
			gShapeManager.getFrameSize(&width, &height, node->object.type(), node->object.frame());
			ShapeManager_drawItem(&gShapeManager, region.x + node->x, region.y + node->y, node->object, target);
		}
	}
}

uint8_t ItemGrid::accepts(objref moved, int16_t x, int16_t y)
{
	objref destination = container;
	ItemNode *node = 0;
	uint8_t nested = 0;
	int16_t result;
	node = find(x + offsetX, y + offsetY);
	if (node && node->object.valid()) {
		objref target = node->object;
		if (CanStackWith(&target, moved)) {
			objref owner = GetOuterContainer(container, moved);
			if (Item_isOkayToTake(&owner) || NPCRef(owner).isBody()) {
				MarkItemOkayToTake(moved);
				Item_clearTemporary(&moved);
			}
			Item_setQuantity(moved,
				Item_getQuantity(&target) + Item_getQuantity(&moved), 0);
			Item_setQuantity(target, 0, 0);
			PlaceDraggedInContainer(&moved, destination);
			List_unlink(&items, node);
			List_insertAtTail(&items, node);
			node->object = objref(moved.off);
			return 1;
		}
		if ((uint8_t)(CLASS_FLAGS(target) & CLASS_CONTENTS)) {
			destination = target;
			nested = 1;
		}
	}
	result = TryToPlaceItem(destination, nested, MARK_TAKEN);
	switch (result) {
	case 0:
		/* a place is a byte; keep one just past the left or top at the edge */
		if (container == destination)
			items.append(moved, x > region.x ? x - region.x : 0, y > region.y ? y - region.y : 0);
		return 1;
	case 1: ReportNoCanDo(4); break;
	case 2: case 3: ReportNoCanDo(0); break;
	case 4: ReportNoCanDo(5); break;
	}
	return 0;
}

ProportionalTextPrinter StatsTextPrinter;

extern "C" void ResetContgumpGlobals(void)
{
	column = 0;
	row = 0;
	rowHeight = 0;
	inset = 0;
	memset((void *)&StatsTextPrinter, 0, sizeof(StatsTextPrinter));
}

extern "C" void ConstructContgumpGlobals(void)
{
	new (&StatsTextPrinter) ProportionalTextPrinter();
}
