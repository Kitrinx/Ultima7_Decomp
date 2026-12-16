#include "u7/corpus.h"

#include <stdio.h>
#include <string.h>

/* Writes the records of a changed USECODE that differ from the base, or are new, as a patch:
 * a USECODE holding only those records, which Ultima VII Modern loads over the base. */
int main(int argc, char **argv) {
	if (argc != 4) {
		fprintf(stderr, "usage: u7ucpatch <base USECODE> <changed USECODE> <patch>\n");
		return 2;
	}

	U7Corpus base, changed;
	U7Result result = u7_corpus_load(argv[1], &base);
	if (result != U7_OK) {
		fprintf(stderr, "%s: %s\n", argv[1], u7_result_name(result));
		return 1;
	}
	result = u7_corpus_load(argv[2], &changed);
	if (result != U7_OK) {
		fprintf(stderr, "%s: %s\n", argv[2], u7_result_name(result));
		u7_corpus_release(&base);
		return 1;
	}

	/* A patch can replace and add functions, not take one away. */
	int status = 0;
	for (size_t i = 0; i < base.count; ++i) {
		if (u7_corpus_find(&changed, base.functions[i].function_id) == NULL) {
			fprintf(stderr, "fn_%04X is in the base but not the changed USECODE\n",
					base.functions[i].function_id);
			status = 1;
		}
	}

	FILE *out = status == 0 ? fopen(argv[3], "wb") : NULL;
	if (status == 0 && out == NULL) {
		fprintf(stderr, "%s: cannot write\n", argv[3]);
		status = 1;
	}
	size_t replaced = 0, added = 0;
	for (size_t i = 0; status == 0 && i < changed.count; ++i) {
		const U7Function *function = &changed.functions[i];
		const U7Function *old = u7_corpus_find(&base, function->function_id);
		const uint8_t *record = changed.bytes + function->record_offset;

		if (old != NULL && old->record_size == function->record_size
				&& memcmp(base.bytes + old->record_offset, record, function->record_size) == 0)
			continue;
		if (fwrite(record, 1, function->record_size, out) != function->record_size) {
			fprintf(stderr, "%s: cannot write\n", argv[3]);
			status = 1;
		}
		printf("  %s fn_%04X\n", old != NULL ? "replaces" : "adds", function->function_id);
		if (old != NULL)
			replaced++;
		else
			added++;
	}
	if (out != NULL && fclose(out) != 0)
		status = 1;
	if (status == 0)
		printf("%s: %zu replaced, %zu added\n", argv[3], replaced, added);
	u7_corpus_release(&base);
	u7_corpus_release(&changed);
	return status;
}
