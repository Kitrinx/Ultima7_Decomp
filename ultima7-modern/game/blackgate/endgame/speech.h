#ifndef BG_ENDGAME_SPEECH_H
#define BG_ENDGAME_SPEECH_H

namespace BgEndgame {

/* A Creative Voice file in memory, streamed block by block to the speech output from a marker on.
 * It is fed each clock tick, as the sound card's interrupt fed it. */
struct SpeechStream {
	uint8_t *source;
	int32_t length;
	uint8_t active;
	uint8_t type;
	int32_t offset;
	int32_t blockEnd;
	int32_t blockSize;
	int32_t left;
	uint16_t repeats;
	SpeechStream(uint8_t *voc, int32_t size);
	~SpeechStream();
	uint8_t peekByte(int32_t at) { return at < length ? source[at] : 0; }
	uint16_t peekWord(int32_t at) { return (uint16_t) (peekByte(at) | peekByte(at + 1) << 8); }
	void readHeader();
	uint8_t nextBlock();
	void play(int16_t marker, int16_t hqSlot);
	void service();
	uint8_t isDone();
	void stopPlayback();
};

}

#endif
