#ifndef MODEL_H
#define MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { WIDTH = 960, HEIGHT = 540, PIPE_WIDTH = 68, COIN_RADIUS = 8, CONTINUE_COST = 3,
       SHIELD_COST = 2, SHIELD_GRACE = 60, GATE_PERIOD = 360, STREAK_TARGET = 3,
       SPACING = 300, POOL_SIZE = 4, BIRD_RADIUS = 13 };
#define STEP (1.0 / 120.0)

typedef struct { double x, y; } Position;
typedef struct { Position center; double velocity; } Bird;
typedef enum { CLASSIC, EXPERT } Difficulty;
typedef struct {
    double x;
    int gap_top, gap_height, coin_y, motion_tick; /* -1 for a stationary gate */
    bool scored, coin_taken;
} PipePair;
typedef struct {
    PipePair *items;
    size_t capacity, count;
    uint32_t random_state;
    int last_center, gate_cycle;
} PipePool;
typedef enum { READY, PLAYING, PAUSED, GAME_OVER } Phase;
typedef struct {
    Phase phase;
    Bird bird;
    PipePool pipes;
    Difficulty mode;
    int score, best, coins, streak, grace_ticks;
    int day, daily_best; /* UTC YYYYMMDD, zero for a regular flight */
    bool shield;
    bool continued;
    double accumulator;
    bool flap_pending, save_pending, save_failed, restart_failed;
} Game;

bool pipes_create(PipePool *pool, uint32_t seed);
void pipes_destroy(PipePool *pool);
void pipes_reset(PipePool *pool, int gap_height, bool moving);
void pipes_move(PipePool *pool, double distance, int gap_height, bool moving);
int pipe_top(const PipePair *p);
int pipe_coin_y(const PipePair *p);
bool pipes_hit(const PipePair *pair, const Bird *bird);
Game *game_create(uint32_t seed, int best);
void game_destroy(Game *game);
bool game_restart(Game **game);
void game_toggle_mode(Game *game);
void game_daily(Game *game, int day, int best);
void game_update_record(Game *game);
bool game_buy_shield(Game *game);
bool game_continue(Game *game);
int game_gap(const Game *game);
int game_level(const Game *game);
int game_speed(const Game *game);
void game_frame(Game *game, bool action, bool pause, double elapsed);

#endif
