#include <stdlib.h>
#include <string.h>
#include "uclinks.h"

/* what one load holds; its block also takes LinkedRoutines and a UsecodeRoutine */
#define MOST_LINKED         35
#define MOST_LINKED_BYTES   (0xffff - 146)

static uint16_t Word(const uint8_t *p)
{
	return (uint16_t) (p[0] | p[1] << 8);
}

static void PutWord(uint8_t *p, uint16_t value)
{
	p[0] = (uint8_t) value;
	p[1] = (uint8_t) (value >> 8);
}

const char *RecordsProblem(const uint8_t *data, int32_t size, uint16_t *id)
{
	int32_t at = 0;

	*id = 0;
	while (at < size) {
		if (size - at < 6)
			return "a record is cut short";
		*id = Word(data + at);
		int32_t end = at + 4 + Word(data + at + 2);
		int32_t counts = at + 6 + Word(data + at + 4);
		if (*id >= MAX_FUNCTIONS)
			return "a function number is too large";
		if (end > size || at + 6 > end || counts + 6 > end
				|| counts + 6 + 2 * Word(data + counts + 4) > end)
			return "a record is damaged";
		at = end;
	}
	return 0;
}

static int CompareIds(const void *a, const void *b)
{
	return *(const uint16_t *) a - *(const uint16_t *) b;
}

/* Function root and every one it can reach through calls, in tree, by number. */
static uint16_t Closure(const uint8_t *usecode, const int32_t *where, uint16_t root, uint16_t *tree,
	uint16_t *stack, uint8_t *seen)
{
	uint16_t count = 0, top = 0;

	memset(seen, 0, MAX_FUNCTIONS);
	stack[top++] = root;
	seen[root] = 1;
	while (top > 0) {
		uint16_t current = stack[--top];

		tree[count++] = current;
		const uint8_t *record = usecode + where[current];
		const uint8_t *counts = record + 6 + Word(record + 4);
		for (uint16_t i = 0; i < Word(counts + 4); i++) {
			uint16_t target = Word(counts + 6 + i * 2);

			if (!seen[target]) {
				seen[target] = 1;
				stack[top++] = target;
			}
		}
	}
	qsort(tree, count, sizeof *tree, CompareIds);
	return count;
}

const char *BuildLinkTables(const uint8_t *usecode, int32_t size, int32_t patched, LinkTables *out,
	uint16_t *id)
{
	int32_t *where = (int32_t *) malloc(MAX_FUNCTIONS * sizeof *where);
	uint8_t *seen = (uint8_t *) malloc(MAX_FUNCTIONS);
	uint16_t *stack = (uint16_t *) malloc(MAX_FUNCTIONS * sizeof *stack);
	uint16_t *tree = (uint16_t *) malloc(MAX_FUNCTIONS * sizeof *tree);
	uint8_t *one = 0, *two = 0;
	uint16_t highest = 0;
	int32_t at, entries = 0, capacity = 0;
	const char *problem = RecordsProblem(usecode, size, id);

	if (!where || !seen || !stack || !tree)
		problem = "out of memory";
	if (problem)
		goto done;
	for (at = 0; at < MAX_FUNCTIONS; at++)
		where[at] = -1;
	for (at = 0; at < size; at += 4 + Word(usecode + at + 2)) {
		uint16_t number = Word(usecode + at);

		where[number] = at;
		if (number > highest)
			highest = number;
	}
	/* a call to a missing function would load another record in its place */
	for (at = 0; at < size; at += 4 + Word(usecode + at + 2)) {
		const uint8_t *counts = usecode + at + 6 + Word(usecode + at + 4);

		*id = Word(usecode + at);
		for (uint16_t i = 0; i < Word(counts + 4); i++) {
			uint16_t target = Word(counts + 6 + i * 2);

			if (target >= MAX_FUNCTIONS || where[target] < 0) {
				problem = "a function calls one that is missing";
				goto done;
			}
		}
	}
	one = (uint8_t *) malloc((highest + 2) * 4);
	if (one == 0) {
		problem = "out of memory";
		goto done;
	}
	for (*id = 0; *id <= highest; (*id)++) {
		uint16_t count;
		uint32_t total = 0;
		uint8_t takesPatch = 0;

		PutWord(one + *id * 4, (uint16_t) entries);
		if (where[*id] < 0) {
			PutWord(one + *id * 4 + 2, 0xffff);
			continue;
		}
		count = Closure(usecode, where, *id, tree, stack, seen);
		for (uint16_t i = 0; i < count; i++) {
			total += Word(usecode + where[tree[i]] + 2);
			takesPatch |= where[tree[i]] >= patched;
		}
		if (takesPatch && (count > MOST_LINKED || total > MOST_LINKED_BYTES)) {
			problem = "a function would load more code than the game can hold";
			goto done;
		}
		if (entries + count > 0xffff) {
			problem = "the functions take too many links";
			goto done;
		}
		PutWord(one + *id * 4 + 2, (uint16_t) total);
		if (entries + count > capacity) {
			capacity = (entries + count) * 2;
			uint8_t *grown = (uint8_t *) realloc(two, capacity * 4);
			if (grown == 0) {
				problem = "out of memory";
				goto done;
			}
			two = grown;
		}
		for (uint16_t i = 0; i < count; i++, entries++) {
			PutWord(two + entries * 4, (uint16_t) where[tree[i]]);
			PutWord(two + entries * 4 + 2, (uint16_t) (where[tree[i]] >> 16));
		}
	}
	PutWord(one + (highest + 1) * 4, (uint16_t) entries);
	PutWord(one + (highest + 1) * 4 + 2, 0);
	out->linkdep1 = one;
	out->linkdep2 = two;
	out->count = (uint16_t) (highest + 1);
done:
	free(where);
	free(seen);
	free(stack);
	free(tree);
	if (problem) {
		free(one);
		free(two);
	}
	return problem;
}
