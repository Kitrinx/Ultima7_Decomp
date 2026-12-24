#ifndef PRELOAD_H
#define PRELOAD_H

struct AudioOptions {
	uint8_t music, speech, effects;
};

/* The sound setup: a music device with its port, and a digital device. */
struct SoundConfig {
	int8_t device;            /* 's' Sound Blaster, 'a' Adlib, 'r' Roland, 'p' none */
	int16_t musicPort, speechPort, irq, dma;
	uint8_t speechEnabled, optionEnabled;
#ifdef __cplusplus
	SoundConfig();
	void reset();
	void readConfig(char *name);
	void close();
	uint8_t isRoland();
	uint8_t isAdlib();
	uint8_t isSoundBlaster();
	uint8_t hasMusic();
	uint8_t getSpeechEnabled() { return speechEnabled; }
	uint8_t getOptionEnabled() { return optionEnabled; }
	int16_t getSpeechPort() { return speechPort; }
	int16_t getIrq() { return irq; }
	int16_t getDma() { return dma; }
#endif
};
struct Speech;

/* Audio settings: each is 0 unset, AUDIO_OFF or AUDIO_ON. */
#define AUDIO_OFF   1
#define AUDIO_ON    2

extern Speech SpeechPlayer;

uint8_t GetAudioOptions(uint8_t *music, uint8_t *speech, uint8_t *effects);
uint8_t SetAudioState(uint8_t music, uint8_t speech, uint8_t effects);

extern "C" int16_t CursorX, CursorY;
extern "C" uint8_t CursorDrawn, CursorTracking;
extern char *const U7MapFileName;
extern char *const U7IregFileFormat;
extern char *const U7ChunksFileName;
extern char *const ShpDimsFileName;
extern char OptionDelimiters[];
extern char MusicKeyword[];
extern char SpeechKeyword[];
extern char SfxKeyword[];
extern const char InterruptKeyword[];
extern const char PortKeyword[];
extern const char AdlibKeyword[];
extern const char RolandKeyword[];
extern char OnKeyword[];
extern char OffKeyword[];
extern const char CheatPassword[];
extern "C" uint8_t CheatStart;
extern SoundConfig SoundSetup;
#ifdef __cplusplus
extern "C" {
#endif
void InitGameSystems();
void ParseCommandLine(int16_t argc, char **argv);
void ConfigureSound(char *configuration, char *preferences);
#ifdef __cplusplus
}
#endif
uint8_t ReadAudioOptions(char *filename, AudioOptions *settings);

#endif
