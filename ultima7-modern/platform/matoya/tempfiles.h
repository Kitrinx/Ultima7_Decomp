#ifndef TEMPFILES_H
#define TEMPFILES_H

#include <stdbool.h>
#include <stdint.h>

/* A temporary file held in memory. Names are DOS names, in any case. */
typedef struct temp_file temp_file;

/* Whether the name is a temporary file's (*.$$$). */
bool temp_is_name(const char *dos);
temp_file *temp_find(const char *dos);
/* Makes the file, or empties the one there. */
temp_file *temp_create(const char *dos);
void temp_remove(temp_file *file);
void temp_remove_all(void);

int32_t temp_size(const temp_file *file);
int32_t temp_read(const temp_file *file, int32_t position, void *buffer, int32_t count);
int32_t temp_write(temp_file *file, int32_t position, const void *buffer, int32_t count);
bool temp_set_size(temp_file *file, int32_t size);
/* Writes the file to a path on disk. */
bool temp_save(const temp_file *file, const char *path);

#endif
