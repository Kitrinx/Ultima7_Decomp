#ifndef SLIDER_H
#define SLIDER_H

#include "gumps.h"

/* A button that repeats while held. */
struct RepeatButton : SizedSprite {
	RepeatButton(int shape) : SizedSprite(shape) {}
	unsigned char handle(MouseState *);
};

#include "itable.h"

/* A number picker: a thumb dragged along a bar, with step buttons either side. */
struct SliderGump : Control {
	ProportionalTextPrinter text;
	SizedSprite accept;
	RepeatButton down, up;
	int thumbShape, backgroundShape, endShape;
	int minimum, maximum, step;
	int left, right, x, y, value;
	SliderGump(int, int, int, int, int, int);
	void moveTo(int, int);
	void draw(View *);
	unsigned char handle(MouseState *);
	void drag();
	void stepDown();
	void stepUp();
	int valueToX(int);
	int xToValue(int);
};

#endif
