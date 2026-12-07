#ifndef RECORD_H
#define RECORD_H
#include <stdbool.h>
#include <stddef.h>
bool atomic_write(const char *path, const void *data, size_t size);
int record_load(const char *path);
bool record_save(const char *path, int score);
#endif
