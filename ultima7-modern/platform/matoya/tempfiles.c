/* The game's temporary files (*.$$$), kept in memory instead of on disk.
 *
 * The game writes a map region out when the party leaves it, and reads it back on return:
 *
 *   leave region 4B  -> GAMEDAT\U7IREG4B.$$$
 *   come back        <- GAMEDAT\U7IREG4B.$$$
 *   save the game    -> renamed to GAMEDAT\U7IREG4B, and only then written to disk
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tempfiles.h"

struct temp_file {
	temp_file *next;
	char name[256];
	uint8_t *data;
	int32_t size, capacity;
};

static temp_file *first;

/* One spelling for each file: ".\\temp0003.$$$" is TEMP0003.$$$. */
static bool plain_name(const char *dos, char name[256])
{
	size_t n = 0;

	if (isalpha((unsigned char) dos[0]) && dos[1] == ':')
		dos += 2;
	while (*dos != '\0') {
		if (*dos == '/' || *dos == '\\') {
			dos++;
			continue;
		}
		if (dos[0] == '.' && (dos[1] == '/' || dos[1] == '\\')) {
			dos += 2;
			continue;
		}
		if (n > 0)
			name[n++] = '\\';
		while (*dos != '\0' && *dos != '/' && *dos != '\\') {
			if (n >= 254)
				return false;
			name[n++] = (char) toupper((unsigned char) *dos++);
		}
	}
	name[n] = '\0';
	return n > 0;
}

bool temp_is_name(const char *dos)
{
	const char *dot = strrchr(dos, '.');

	return dot != NULL && strcmp(dot, ".$$$") == 0;
}

temp_file *temp_find(const char *dos)
{
	char name[256];

	if (!plain_name(dos, name))
		return NULL;
	for (temp_file *t = first; t != NULL; t = t->next) {
		if (strcmp(t->name, name) == 0)
			return t;
	}
	return NULL;
}

temp_file *temp_create(const char *dos)
{
	temp_file *t = temp_find(dos);

	if (t != NULL) {
		t->size = 0;
		return t;
	}
	t = calloc(1, sizeof *t);
	if (t == NULL)
		return NULL;
	if (!plain_name(dos, t->name)) {
		free(t);
		return NULL;
	}
	t->next = first;
	first = t;
	return t;
}

void temp_remove(temp_file *file)
{
	for (temp_file **link = &first; *link != NULL; link = &(*link)->next) {
		if (*link == file) {
			*link = file->next;
			free(file->data);
			free(file);
			return;
		}
	}
}

void temp_remove_all(void)
{
	while (first != NULL)
		temp_remove(first);
}

int32_t temp_size(const temp_file *file)
{
	return file->size;
}

int32_t temp_read(const temp_file *file, int32_t position, void *buffer, int32_t count)
{
	int32_t left = file->size - position;

	if (left <= 0)
		return 0;
	if (count > left)
		count = left;
	if (count > 0)
		memcpy(buffer, file->data + position, (size_t) count);
	return count;
}

/* Makes room for size bytes and clears any gap past the old end. */
static bool grow(temp_file *file, int32_t size)
{
	if (size > file->capacity) {
		int32_t capacity = size > INT32_MAX / 2 ? size : size < 2048 ? 4096 : size * 2;
		uint8_t *data = realloc(file->data, (size_t) capacity);

		if (data == NULL)
			return false;
		file->data = data;
		file->capacity = capacity;
	}
	if (size > file->size)
		memset(file->data + file->size, 0, (size_t) (size - file->size));
	return true;
}

int32_t temp_write(temp_file *file, int32_t position, const void *buffer, int32_t count)
{
	if (count == 0)
		return 0;
	if (count > INT32_MAX - position || !grow(file, position + count))
		return -1;
	memcpy(file->data + position, buffer, (size_t) count);
	if (position + count > file->size)
		file->size = position + count;
	return count;
}

bool temp_set_size(temp_file *file, int32_t size)
{
	if (!grow(file, size))
		return false;
	file->size = size;
	return true;
}

bool temp_save(const temp_file *file, const char *path)
{
	FILE *f = fopen(path, "wb");
	bool ok;

	if (f == NULL)
		return false;
	ok = file->size == 0 || fwrite(file->data, 1, (size_t) file->size, f) == (size_t) file->size;
	if (fclose(f) != 0)
		ok = false;
	if (!ok)
		remove(path);
	return ok;
}
