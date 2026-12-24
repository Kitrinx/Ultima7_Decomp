#ifndef CONVMGR_H
#define CONVMGR_H

#include "gumps.h"

struct ConvMgr;

/* A screen rectangle, corners included. */
struct Rect : Point {
	int16_t x1, y1;
	Rect() { x1 = 0; y1 = 0; }
	Rect(int16_t a, int16_t b, int16_t c, int16_t d) : Point(a, b) { x1 = c; y1 = d; }
	void set(int16_t a, int16_t b) { x = a; y = b; x1 = -1; y1 = -1; }
	void set(int16_t a, int16_t b, int16_t c, int16_t d) { x = a; y = b; x1 = c; y1 = d; }
	int16_t width() { return x1 - x + 1; }
	int16_t height() { return y1 - y + 1; }
	void moveTo(int16_t a, int16_t b) { x1 = a + (x1 - x); y1 = b + (y1 - y); x = a; y = b; }
	int16_t contains(int16_t a, int16_t b) { return (x <= a) & (x1 >= a) & (y <= b) & (y1 >= b); }
};

/* A face, drawn at a corner of `where`. */
struct FaceGump : Control {
	int16_t shape;
	Rect where;
	int16_t frame;
	FaceGump(int16_t x, int16_t y);
	FaceGump(const Rect &r);
	void set(int16_t shape, int16_t frame, uint8_t absolute);
	void moveTo(int16_t x, int16_t y);
	uint8_t handle(MouseState *);
	void draw(View *);
};

/* The answers, laid out in lines; `top` is the first line shown. */
struct AnswerPane : Control {
	Rect bounds;
	uint8_t lines;
	int16_t top;
	AnswerPane(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
	void layout();
	void moveTo(int16_t x, int16_t y);
	uint8_t handle(MouseState *);
	void draw(View *);
	void scrollUp();
	void scrollDown();
};

/* The gump that lists the answers. */
struct AnswerGump : Control {
	AnswerPane options;
	Rect bounds;
	int16_t unusedWord;
	AnswerGump(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
	void moveTo(int16_t x, int16_t y);
	uint8_t handle(MouseState *);
	void draw(View *);
};

/* A box of text lines, `width` characters each. */
struct TextBox : Control {
	Rect r;
	int16_t used;
	char *text;
	int16_t width;
	int16_t height;
	int8_t centered;
	TextBox(const Rect &r, int16_t width, int16_t height);
	~TextBox();
	void add(char *s);
	void moveTo(int16_t x, int16_t y);
	uint8_t handle(MouseState *);
	void draw(View *);
	int16_t lines();
};

extern ConvMgr ConversationManager;
extern int16_t ConversationMode;
extern int16_t FaceNPC[2];
extern int16_t SpeakingFace;
extern int16_t SpeakerLineCount;
extern AnswerGump *ConversationAnswers;
extern FaceGump *AvatarFace;
extern FaceGump *NPCFaces[2];
extern TextBox *TextBoxes[2];
extern int16_t SavedScreen;
extern int8_t ConversationShown;
extern const int16_t TextBoxLeft[2];
extern const int16_t TextBoxTop[2];
extern const int16_t TextBoxRight[2];
extern const int16_t TextBoxBottom[2];

void CloseConversationGumps(void);
uint8_t OpenConversationGumps(int16_t mode);
void RepaintConversation(void);
uint8_t ShowNPCFace(int16_t npc, int16_t frame);
void ShowFirstNPCFace(void);
void HideNPCFace(int16_t npc);
uint8_t ShowNPCFace0(int16_t npc, int16_t frame);
uint8_t ShowNPCFace1(int16_t npc, int16_t frame);
void HideNPCFace0(void);
void HideNPCFace1(void);
void ClearSecondFace(void);
void SetSpeakingFace(int16_t n);
uint8_t ChangeNPCFace0(int16_t frame);
uint8_t ChangeNPCFace1(int16_t frame);
uint8_t OpenBook(int16_t type);
void AdvanceTextBox(void);
uint8_t IsOnLeftPage(void);
void AddConversationText(char *text);
void WaitForAnswer(void);
void WaitForTextClick(void);
void ClearSpeakerText(void);
void ClearTextBox(int16_t n);
void GetTextBoxSize(int16_t *width, int16_t *lines);
int16_t GetTextCharWidth(int8_t c);
void ShowSignGump(int16_t shape, char *text);
void EndConversation(void);
void RunOptionsLoop(void);
void ShowSpeaker(int16_t npc, int16_t frame);
void ShowFirstSpeaker(void);
void RemoveSpeaker(int16_t npc);
void ShowSpeaker0(int16_t npc, int16_t frame);
void ShowSpeaker1(int16_t npc, int16_t frame);
void RemoveSpeaker0(void);
void RemoveSpeaker1(void);
void ClearSecondSpeaker(void);
void SetSpeakerSlot(int16_t n);
void ChangeSpeaker0(int16_t frame);
void ChangeSpeaker1(int16_t frame);
void ShowSign(int16_t shape, char *text);
void BeginConversation(int16_t type);

#endif
