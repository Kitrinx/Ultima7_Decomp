#ifndef BG_INITSND_H
#define BG_INITSND_H

namespace BgSound {

/* The sound setup: a music device with its port, and a digital device. */
struct SoundConfig {
	int8_t device;            /* 's' Sound Blaster, 'a' Adlib, 'r' Roland, 'p' none */
	int16_t musicPort, speechPort, irq, dma;
	uint8_t speechEnabled;
	SoundConfig();
	void reset();
	void readConfig(char *name);
	void close();
	uint8_t isRoland();
	uint8_t isAdlib();
	uint8_t isSoundBlaster();
	uint8_t hasMusic();
};

void InitRolandVoices(void);
void UploadRolandPatches(void);
uint8_t InitSound(void);
void ShutDownSound(void);
uint8_t AllocMusicBuffers(void);
uint8_t AllocSfxBuffers(void);

}

#endif
