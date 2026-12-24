#ifndef VIEW_H
#define VIEW_H

#include "geometry.h"
#include "lowlevel.h"
#include "arena.h"

/* The original width; the game's screen is ScreenWidth wide, up to SCREEN_MAX_WIDTH. */
#define SCREEN_WIDTH 320
#define SCREEN_MAX_WIDTH 432
#define SCREEN_HEIGHT 200

struct RowTable {
	int32_t address;
#ifdef __cplusplus
	RowTable() { address = 0; }
	int32_t set(int32_t value) { return address = value; }
	void setRow(uint16_t row, int32_t value) { SetRowAddress(row, value, get()); }
	int32_t get() { return address; }
#endif
};

struct View {
	int16_t segment;
	struct RowTable rowTable;
	struct Rect clip;
#ifdef __cplusplus
	View() : segment(0) {}
	void setSegment(int16_t value) { segment = value; }
#endif
};

#ifdef __cplusplus
extern "C" View ScreenView;
extern View Viewport;
#else
extern struct View ScreenView;
extern struct View Viewport;
#endif

#ifdef __cplusplus
extern "C" {
#endif
void DrawLine(struct View *view, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int8_t color);
void FillRectangle(struct View *view, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int8_t color);
#ifdef __cplusplus
}
#endif

#endif
