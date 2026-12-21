#ifndef CONVMGR_H
#define CONVMGR_H

#include "gumps.h"

struct ConvMgr;

/* A screen rectangle, corners included. */
struct Rect : Point {
	int x1, y1;
	Rect() { x1 = 0; y1 = 0; }
	Rect(int a, int b, int c, int d) : Point(a, b) { x1 = c; y1 = d; }
	void set(int a, int b) { x = a; y = b; x1 = -1; y1 = -1; }
	void set(int a, int b, int c, int d) { x = a; y = b; x1 = c; y1 = d; }
	int width() { return x1 - x + 1; }
	int height() { return y1 - y + 1; }
	void moveTo(int a, int b) { x1 = a + (x1 - x); y1 = b + (y1 - y); x = a; y = b; }
	int contains(int a, int b) { return (x <= a) & (x1 >= a) & (y <= b) & (y1 >= b); }
};

/* A face, drawn at a corner of `where`. */
struct FaceGump : Control {
	int shape;
	Rect where;
	int frame;
	FaceGump(int x, int y);
	FaceGump(Rect &r);
	void set(int shape, int frame, char absolute);
	void moveTo(int x, int y);
	unsigned char handle(MouseState *);
	void draw(View *);
};

/* The answers, laid out in lines; `top` is the first line shown. */
struct AnswerPane : Control {
	Rect bounds;
	unsigned char lines;
	int top;
	AnswerPane(int x0, int y0, int x1, int y1);
	void layout();
	void moveTo(int x, int y);
	unsigned char handle(MouseState *);
	void draw(View *);
	void scrollUp();
	void scrollDown();
};

/* The arrows that scroll the answers. */
struct AnswerScroller : Control {
	int x;
	int y;
	int height;
	SizedSprite up;
	SizedSprite down;
	AnswerScroller(int x, int y, int height);
	void moveTo(int x, int y);
	unsigned char handle(MouseState *);
	void draw(View *);
};

/* The gump that lists the answers. */
struct AnswerGump : Control {
	AnswerPane options;
	Rect bounds;
	int unusedWord;
	AnswerGump(int x0, int y0, int x1, int y1);
	void moveTo(int x, int y);
	unsigned char handle(MouseState *);
	void draw(View *);
};

/* A box of text lines, `width` characters each. */
struct TextBox : Control {
	Rect r;
	int used;
	char *text;
	int width;
	int height;
	char centered;
	TextBox(Rect &r, int width, int height);
	~TextBox();
	void add(char far *s);
	void moveTo(int x, int y);
	unsigned char handle(MouseState *);
	void draw(View *);
	int lines();
};

extern ConvMgr ConversationManager;
extern int ConversationMode;
extern int FaceNPC[2];
extern int SpeakingFace;
extern int SpeakerLineCount;
extern AnswerGump *ConversationAnswers;
extern FaceGump *AvatarFace;
extern FaceGump *NPCFaces[2];
extern TextBox *TextBoxes[2];
extern int SavedScreen;
extern char ConversationShown;
extern int TextBoxLeft[2];
extern int TextBoxTop[2];
extern int TextBoxRight[2];
extern int TextBoxBottom[2];

void CloseConversationGumps(void);
unsigned char OpenConversationGumps(int mode);
void RepaintConversation(void);
unsigned char ShowNPCFace(int npc, int frame);
void ShowFirstNPCFace(void);
void HideNPCFace(int npc);
unsigned char OpenBook(int type);
void AdvanceTextBox(void);
unsigned char IsOnLeftPage(void);
void AddConversationText(char far *text);
void WaitForAnswer(void);
void WaitForTextClick(void);
void ClearSpeakerText(void);
void ClearTextBox(int n);
void GetTextBoxSize(int *width, int *lines);
void GetTextCharWidth(char c);
void ShowSignGump(int shape, char *text);
void EndConversation(void);
void RunOptionsLoop(void);
void ShowSpeaker(int npc, int frame);
void ShowFirstSpeaker(void);
void RemoveSpeaker(int npc);
void ShowSign(int shape, char *text);
void BeginConversation(int type);

#endif
