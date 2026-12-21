#ifndef LSGUMP_H
#define LSGUMP_H

#include "gumps.h"

/* A save slot's editable name. */
struct SaveSlot : CounterSprite {
	char text[80];
	SaveSlot(int n) : CounterSprite(n) {}
	void draw(View *);
	void edit(unsigned key, unsigned char replace);
};

/* The yes or no question box. */
struct YesNoGump : Sprite {
	SizedSprite yes, no;
	Sprite message;
	YesNoGump(int);
	unsigned char handle(MouseState *);
	void moveTo(int, int);
	void draw(View *);
};

unsigned char far DoYesNoDialog(int);

extern ProportionalTextPrinter SaveSlotTextPrinter;

#include "itable.h"
#include "systimer.h"

/* The save, load and options dialog. */
struct SaveGump : Control {
	SaveSlot *slots[10];
	unsigned char occupied[10];
	int selected;
	SizedSprite load, save, quit, close;
	CounterSprite music, speech, effects;
	int shape, cursorImage;
	Rectangle bounds;
	Timer cursorTimer;
	char savedText[80];
	unsigned char cursorVisible, replaceText;
	unsigned char musicState, speechState, effectsState;
	SaveGump();
	~SaveGump();
	void syncAudio();
	void moveTo(int, int);
	void draw(View *);
	void blink(unsigned char);
	unsigned char saveGame();
	unsigned char loadGame();
	void select(int);
	unsigned char handle(MouseState *);
};

#endif
