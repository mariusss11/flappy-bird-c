#include "model.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>

Game *game_create(uint32_t seed, int best)
{
    Game *game = calloc(1, sizeof *game);
    if (!game)
        return NULL;
    if (!pipes_create(&game->pipes, seed))
    {
        free(game);
        return NULL;
    }
    game->phase = READY;
    pipes_reset(&game->pipes, game_gap(game), false);
    game->bird.center = (Position){200, HEIGHT / 2};
    game->best = best;
    return game;
}

void game_destroy(Game *game)
{
    if (!game)
        return;
    pipes_destroy(&game->pipes);
    free(game);
}

bool game_restart(Game **game)
{
    Game *old = *game;
    Game *fresh = game_create(old->pipes.random_state, old->best);
    if (!fresh)
    {
        old->restart_failed = true;
        return false;
    }
    if (old->day)
        game_daily(fresh, old->day, old->daily_best);
    else if (old->mode == EXPERT)
        game_toggle_mode(fresh);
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
    return (game->mode == EXPERT ? 225 : 195) + 15 * game_level(game);
}

int game_gap(const Game *game)
{
    return (game->mode == EXPERT ? 120 : 144) - 6 * game_level(game);
}

void game_toggle_mode(Game *game)
{
    if (game->phase != READY)
        return;
    game->day = 0;
    game->mode = game->mode == CLASSIC ? EXPERT : CLASSIC;
    pipes_reset(&game->pipes, game_gap(game), false);
}

void game_daily(Game *game, int day, int best)
{
    if (game->phase != READY)
        return;
    game->day = day;
    game->daily_best = best;
    game->mode = EXPERT;
    game->pipes.random_state = (uint32_t)day * 2654435761u;
    pipes_reset(&game->pipes, game_gap(game), false);
}

static bool moving_gates(const Game *game)
{
    return game->mode == EXPERT && game_level(game) >= 2;
}

bool game_buy_shield(Game *game)
{
    if (game->phase != PLAYING || game->shield || game->coins < SHIELD_COST)
        return false;
    game->coins -= SHIELD_COST;
    game->shield = true;
    return true;
}

bool game_continue(Game *game)
{
    if (game->phase != GAME_OVER || (game->continued && game->coins < CONTINUE_COST))
        return false;
    if (game->continued)
        game->coins -= CONTINUE_COST;
    game->continued = true;
    game->streak = 0;
    if (game->day)
        game->pipes.random_state = (uint32_t)game->day * 2654435761u ^ (uint32_t)game->score ^ 0xa511e9b3u;
    pipes_reset(&game->pipes, game_gap(game), moving_gates(game));
    game->bird = (Bird){.center = {200, HEIGHT / 2}};
    game->phase = PLAYING;
    game->flap_pending = true;
    return true;
}

void game_update_record(Game *game)
{
    int *best = game->day ? &game->daily_best : &game->best;
    if (game->score > *best)
    {
        *best = game->score;
        game->save_pending = true;
    }
}

static bool handle_impact(Game *game, const PipePair *pipe)
{
    if (!game->grace_ticks && !game->shield)
    {
        game->phase = GAME_OVER;
        game->accumulator = 0;
        game_update_record(game);
        return false;
    }
    if (!game->grace_ticks)
    {
        game->shield = false;
        game->grace_ticks = SHIELD_GRACE;
    }
    game->bird.center.y = pipe ? pipe_top(pipe) + pipe->gap_height / 2 : fmin(HEIGHT - BIRD_RADIUS - 12, fmax(BIRD_RADIUS + 12, game->bird.center.y));
    game->bird.velocity = 0;
    return true;
}

static void step(Game *game)
{
    Bird *bird = &game->bird;
    if (game->flap_pending)
        bird->velocity = -315;
    game->flap_pending = false;
    bird->velocity = fmin(430, bird->velocity + 1000 * STEP);
    bird->center.y += bird->velocity * STEP;
    if (game->grace_ticks > 0)
        --game->grace_ticks;
    pipes_move(&game->pipes, game_speed(game) * STEP, game_gap(game), moving_gates(game));
    if (bird->center.y <= BIRD_RADIUS || bird->center.y >= HEIGHT - BIRD_RADIUS)
    {
        if (!handle_impact(game, NULL))
            return;
    }
    for (size_t i = 0; i < game->pipes.count; ++i)
    {
        if (pipes_hit(&game->pipes.items[i], bird))
        {
            if (!handle_impact(game, &game->pipes.items[i]))
                return;
        }
    }
    for (size_t i = 0; i < game->pipes.count; ++i)
    {
        PipePair *p = &game->pipes.items[i];
        if (!p->coin_taken)
        {
            double dx = bird->center.x - (p->x + PIPE_WIDTH / 2);
            double dy = bird->center.y - pipe_coin_y(p);
            int reach = BIRD_RADIUS + COIN_RADIUS;
            if (dx * dx + dy * dy <= reach * reach)
            {
                p->coin_taken = true;
                if (game->coins < INT_MAX)
                    ++game->coins;
                if (++game->streak == STREAK_TARGET)
                {
                    game->streak = 0;
                    if (game->coins < INT_MAX)
                        ++game->coins;
                }
            }
        }
        if (!p->scored && p->x + PIPE_WIDTH < bird->center.x - BIRD_RADIUS)
        {
            p->scored = true;
            if (!p->coin_taken)
                game->streak = 0;
            if (game->score < INT_MAX)
                ++game->score;
        }
    }
}

void game_frame(Game *game, bool action, bool pause, double elapsed)
{
    if (pause && (game->phase == PLAYING || game->phase == PAUSED))
    {
        game->phase = game->phase == PLAYING ? PAUSED : PLAYING;
        return;
    }
    if (game->phase == READY && action)
        game->phase = PLAYING;
    if (game->phase != PLAYING)
        return;
    game->flap_pending |= action;
    /* Discard excess wall time after a stalled frame. */
    game->accumulator += fmin(fmax(0, elapsed), 0.1);
    while (game->phase == PLAYING && game->accumulator >= STEP)
    {
        game->accumulator -= STEP;
        step(game);
    }
}
