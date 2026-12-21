#ifndef LOOK_H
#define LOOK_H

#include <string.h>

/* A line of text read in pieces from pos. */
struct LookScanner {
	char text[80];
	int pos;
	LookScanner() { text[0] = 0; pos = 0; }
	unsigned char empty() { return strcmp(text, "") == 0; }
	unsigned char has(char c) { return strchr(text, c) != 0; }
};
struct objref;

void far ProduceItemDisplayName(char *out, objref *item, unsigned char quantity);
void far LookAtItem(void);

extern char *DescriptFileName;
void far AppendChar(char *s, char c);
void far AppendTextFromTable(char *s, int n, int count, int *table);
void far AppendTextEntry(char *s, int n, int count, int first);
void far AppendTextChoice(char *s, int a, int b, int same, int other);
char far ScanToDelimiter(LookScanner *sc, char *out, char *delims);
void far FormatName(char *out, char *fmt, ...);

#endif
