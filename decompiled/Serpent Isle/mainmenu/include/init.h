#ifndef INIT_H
#define INIT_H

/* Start-up, shutdown and fatal errors. */

/* One hooked interrupt vector and the handler it replaced. */
struct HookRecord {
	struct HookRecord *next;
	int vector;
	long previous;
	int allocated;
};

typedef void interrupt (far *InterruptHandler)();

extern struct HookRecord *InterruptHookList;

#ifdef __cplusplus
extern "C" {
#endif
long far HookInterruptVector(int vector, InterruptHandler handler, struct HookRecord *hook, long far *previous);
void far UnhookInterrupt(int vector);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" void far FatalError(char *, ...);
void far AssertFail(char *, int);
void far HaltWithMessage(char *, int, char *, ...);
void far QuitToDos(void);
#endif

#ifdef __cplusplus
extern "C" {
#endif
void far InitEnvironment(void);
void far ShutDown(void);
#ifdef __cplusplus
}
#endif
void far EndGame(void);
void far ExitForEndgame(void);

extern unsigned char PlainErrors;

extern long ViewportFirstRow;
extern int FlatModeFlags;

#ifdef __cplusplus
/* The BIOS video mode to go back to; 3 is color text. */
struct VideoMode {
	unsigned char mode;
	VideoMode() : mode(3) {}
	void set(unsigned char value) { mode = value; }
};

/* The sound setup: a music device with its port, and a digital device. */
struct SoundConfig {
	char device;            /* 's' Sound Blaster, 'a' Adlib, 'r' Roland, 'p' none */
	int musicPort;
	int speechPort;
	int irq;
	int dma;
	char speechEnabled;
	SoundConfig();
	void reset();
	void readConfig(char *name);
	void close();
	unsigned char isRoland();
	unsigned char isAdlib();
	unsigned char isSoundBlaster();
	unsigned char hasMusic();
	int getIrq() { return irq; }
	int getPort() { return speechPort; }
	int getDma() { return dma; }
	unsigned char hasSpeech() { return speechEnabled; }
};
#endif

#endif
