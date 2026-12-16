#ifndef UCLINKS_H
#define UCLINKS_H

#include <stdint.h>

/* LINKDEP1 and LINKDEP2 built from USECODE records, as the linker builds them: for each function
 * its own record and every one it can reach through calls, by number, with their code size. The
 * last record for a number is the one used. */

/* function numbers below the set bits */
#define MAX_FUNCTIONS       0x1000

struct LinkTables {
	uint8_t *linkdep1, *linkdep2;
	uint16_t count;     /* functions LINKDEP1 lists */
};

/* What is wrong with the records, or 0: each is a number, a size and that many bytes holding
 * data, counts and a call table. id is the function it concerns. */
const char *RecordsProblem(const uint8_t *data, int32_t size, uint16_t *id);

/* Tables for usecode, whose records from patched on are patches (size for none). A function
 * whose load takes a patched record must fit one load. Returns what is wrong, or 0. */
const char *BuildLinkTables(const uint8_t *usecode, int32_t size, int32_t patched, LinkTables *out,
	uint16_t *id);

#endif
