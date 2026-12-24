#ifndef LSGUMP_H
#define LSGUMP_H

#include "gumps.h"

/* A save slot's editable name. */
struct SaveSlot : CounterSprite {
	char text[80];
	SaveSlot(int16_t n) : CounterSprite(n) {}
	void draw(View *);
	void edit(uint16_t key, uint8_t replace);
};

/* The yes or no question box. */
struct YesNoGump : Sprite {
	SizedSprite yes, no;
	Sprite message;
	YesNoGump(int16_t);
	uint8_t handle(MouseState *);
	void moveTo(int16_t, int16_t);
	void draw(View *);
};

uint8_t DoYesNoDialog(int16_t);

extern ProportionalTextPrinter SaveSlotTextPrinter;

#include "itable.h"
#include "systimer.h"

/* The save, load and options dialog. */
struct SaveGump : Control {
	SaveSlot *slots[10];
	uint8_t occupied[10];
	int16_t selected;
	SizedSprite load, save, quit, close;
	CounterSprite music, speech, effects;
	int16_t shape, cursorImage;
	Rectangle bounds;
	Timer cursorTimer;
	char savedText[80];
	uint8_t cursorVisible, replaceText;
	uint8_t musicState, speechState, effectsState;
	SaveGump();
	~SaveGump();
	void syncAudio();
	void moveTo(int16_t, int16_t);
	void draw(View *);
	void blink(uint8_t);
	uint8_t saveGame();
	uint8_t loadGame();
	void select(int16_t);
	uint8_t handle(MouseState *);
};

#endif
