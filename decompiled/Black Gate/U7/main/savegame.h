#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flex.h"

/* The saved-game files and the game directory. */
struct GameFiles {
	int getFreeSaveSpace();
	void saveAll(char *dir, char flag);
	void loadAll(char *dir);
	void loadGame();
	unsigned char hasGameDirectory();
	char *getSaveFileName(int n);
	void getSaveTitle(int n, char *title);
	void restoreGame(int n);
	void saveGame(int n, char *title, char flag);
	void deleteGameDirectory();
};

extern char *InitGameFileName;
extern char *SaveGameFileName;
extern char *SaveFileNameFormat;
extern char *NPCFileName;
long GetDiskFreeBytes(void);
char MakeNewGame(void);

extern GameFiles SaveGameFiles;
extern unsigned char SaveLoadActive;

/* A saved game: a Flex file of the files in the game directory. */
struct SaveGameFile : FlexWriter {
	int pending, next;
	int *slots;
	SaveGameFile();
	~SaveGameFile();
	void flush();
	void add(char *);
	void addMatching(char *);
	void save(char *dir, char *name, char *title, int version, int count);
	void extractPending(char *);
	void extract(char *name, char *dir);
};

long GetArchivedFileSize(char *name);
void ForceDeleteFile(char *name);

#endif
