#ifndef FLIGHT_H
#define FLIGHT_H
#include "model.h"

bool flight_save(const char *path, const Game *game);
Game *flight_load(const char *path);
#endif
