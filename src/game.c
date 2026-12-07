#include "model.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>

Game *game_create(uint32_t seed, int best)
{
    Game *game = calloc(1, sizeof *game);
    if (!game) return NULL;
    if (!pipes_create(&game->pipes, seed)) {
        free(game);
        return NULL;
    }
    game->phase = READY;
    game->bird.center = (Position){200, HEIGHT / 2};
    game->best = best;
    return game;
}

void game_destroy(Game *game)
{
    if (!game) return;
    pipes_destroy(&game->pipes);
    free(game);
}

bool game_restart(Game **game)
{
    Game *old = *game;
    Game *fresh = game_create(old->pipes.random_state, old->best);
    if (!fresh) {
        old->restart_failed = true;
        return false;
    }
    fresh->save_failed = old->save_failed;
    fresh->save_pending = old->save_failed || old->save_pending;
    game_destroy(old);
    *game = fresh;
    return true;
}

int game_level(const Game *game)
{
    int level = game->score / 5;
    return level < 4 ? level : 4;
}

int game_speed(const Game *game)
{
    return 180 + 20 * game_level(game);
}

static void finish(Game *game)
{
    game->phase = GAME_OVER;
    game->accumulator = 0;
    if (game->score > game->best) {
        game->best = game->score;
        game->save_pending = true;
    }
}

static void step(Game *game)
{
    Bird *bird = &game->bird;
    if (game->flap_pending) bird->velocity = -315;
    game->flap_pending = false;
    bird->velocity = fmin(430, bird->velocity + 1000 * STEP);
    bird->center.y += bird->velocity * STEP;
    pipes_move(&game->pipes, game_speed(game) * STEP);
    if (bird->center.y <= BIRD_RADIUS || bird->center.y >= HEIGHT - BIRD_RADIUS) {
        finish(game);
        return;
    }
    for (size_t i = 0; i < game->pipes.count; ++i) {
        if (pipes_hit(&game->pipes.items[i], bird)) {
            finish(game);
            return;
        }
    }
    for (size_t i = 0; i < game->pipes.count; ++i) {
        PipePair *p = &game->pipes.items[i];
        if (!p->scored && p->x + PIPE_WIDTH < bird->center.x - BIRD_RADIUS) {
            p->scored = true;
            if (game->score < INT_MAX) ++game->score;
        }
    }
}

void game_frame(Game *game, bool action, bool pause, double elapsed)
{
    if (pause && (game->phase == PLAYING || game->phase == PAUSED)) {
        game->phase = game->phase == PLAYING ? PAUSED : PLAYING;
        return;
    }
    if (game->phase == READY && action) game->phase = PLAYING;
    if (game->phase != PLAYING) return;
    game->flap_pending |= action;
    /* Discard excess wall time after a stalled frame. */
    game->accumulator += fmin(fmax(0, elapsed), 0.1);
    while (game->phase == PLAYING && game->accumulator >= STEP) {
        game->accumulator -= STEP;
        step(game);
    }
}
