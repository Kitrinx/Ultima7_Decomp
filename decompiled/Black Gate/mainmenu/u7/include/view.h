#ifndef VIEW_H
#define VIEW_H

/* The game screen, VGA mode 13h. */
#define SCREEN_WIDTH    320
#define SCREEN_HEIGHT   200

#ifdef __cplusplus
struct Point {
	int x0, y0;
	Point() { x0 = 0; y0 = 0; }
	Point(int x, int y) { x0 = x; y0 = y; }
};

/* A rectangle, corners included. */
struct Rect : Point {
	int x1, y1;
	Rect() : Point() { x1 = 0; y1 = 0; }
	Rect(int a, int b, int c, int d) : Point(a, b) { x1 = c; y1 = d; }
};
#else
/* A rectangle, corners included. */
struct Rect {
	int x0, y0, x1, y1;
};
#endif

/* A drawing surface, and the rectangle drawing on it is clipped to. */
struct View {
	int segment;
	long rowTable;
	struct Rect clip;
#ifdef __cplusplus
	View() : segment(0), rowTable(0) {}
#endif
};

extern struct View ScreenView;
extern struct View Viewport;

#ifdef __cplusplus
extern "C" {
#endif
void far DrawLine(struct View *view, int x0, int y0, int x1, int y1, char color);
void far FillRectangle(struct View *view, int x0, int y0, int x1, int y1, char color);
#ifdef __cplusplus
}
#endif

#endif
