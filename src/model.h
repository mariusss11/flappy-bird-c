#ifndef MODEL_H
#define MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { WIDTH = 960, HEIGHT = 540, PIPE_WIDTH = 68, GAP = 152,
       SPACING = 300, POOL_SIZE = 4, BIRD_RADIUS = 13 };
#define STEP (1.0 / 120.0)

typedef struct { double x, y; } Position;
typedef struct { Position center; double velocity; } Bird;
typedef struct { double x; int gap_top; bool scored; } PipePair;
typedef struct {
    PipePair *items;
    size_t capacity, count;
    uint32_t random_state;
} PipePool;
typedef enum { READY, PLAYING, PAUSED, GAME_OVER } Phase;
typedef struct {
    Phase phase;
    Bird bird;
    PipePool pipes;
    int score, best;
    double accumulator;
    bool flap_pending, save_pending, save_failed, restart_failed;
} Game;

bool pipes_create(PipePool *pool, uint32_t seed);
void pipes_destroy(PipePool *pool);
void pipes_move(PipePool *pool, double distance);
bool pipes_hit(const PipePair *pair, const Bird *bird);
Game *game_create(uint32_t seed, int best);
void game_destroy(Game *game);
bool game_restart(Game **game);
int game_level(const Game *game);
int game_speed(const Game *game);
void game_frame(Game *game, bool action, bool pause, double elapsed);

#endif
