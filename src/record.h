#ifndef RECORD_H
#define RECORD_H
#include <stdbool.h>
int record_load(const char *path);
bool record_save(const char *path, int score);
#endif
