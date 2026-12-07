#include "model.h"
#include <math.h>
#include <stdlib.h>

static PipePair new_pair(PipePool *pool, double x, int height, bool moving)
{
    pool->random_state = pool->random_state * 1664525u + 1013904223u;
    /* Limit climbs and dives between consecutive openings at top speed. */
    int low = (int)fmax(96, pool->last_center - 104 - height / 2);
    int high = (int)fmin(HEIGHT - height - 96, pool->last_center + 104 - height / 2);
    int top = low + (int)((pool->random_state >> 8) % (high - low + 1));
    pool->last_center = top + height / 2;
    int offset = (pool->random_state & 0x8000u) ? height / 4 : -height / 4;
    pool->gate_cycle = (pool->gate_cycle + 1) % 4;
    return (PipePair){.x = x, .gap_top = top, .gap_height = height,
                      .motion_tick = moving && pool->gate_cycle == 0 ? 0 : -1,
                      .coin_y = top + height / 2 + offset};
}

void pipes_reset(PipePool *pool, int gap_height, bool moving)
{
    pool->last_center = HEIGHT / 2;
    pool->gate_cycle = 0;
    for (size_t i = 0; i < pool->count; ++i) {
        pool->items[i] = new_pair(pool, WIDTH * .75 + SPACING * i, gap_height, moving);
    }
}

bool pipes_create(PipePool *pool, uint32_t seed)
{
    pool->items = calloc(POOL_SIZE, sizeof *pool->items);
    if (!pool->items) return false;
    pool->count = pool->capacity = POOL_SIZE;
    pool->random_state = seed;
    return true;
}

void pipes_destroy(PipePool *pool)
{
    free(pool->items);
    *pool = (PipePool){0};
}

void pipes_move(PipePool *pool, double distance, int gap_height, bool moving)
{
    for (size_t i = 0; i < pool->count; ++i) {
        PipePair *p = &pool->items[i];
        if (p->motion_tick >= 0) p->motion_tick = (p->motion_tick + 1) % GATE_PERIOD;
        p->x -= distance;
        if (p->x + PIPE_WIDTH < 0) {
            *p = new_pair(pool, p->x + SPACING * pool->count, gap_height, moving);
        }
    }
}

static int displacement(const PipePair *p)
{
    if (p->motion_tick < 0) return 0;
    return (int)lround(16 * sin(p->motion_tick * (6.283185307179586 / GATE_PERIOD)));
}

int pipe_top(const PipePair *p)
{
    return p->gap_top + displacement(p);
}

int pipe_coin_y(const PipePair *p)
{
    return p->coin_y + displacement(p);
}

bool pipes_hit(const PipePair *p, const Bird *bird)
{
    /* Nearest point on either rectangle, including its inside corners. */
    double dx = bird->center.x - fmax(p->x, fmin(bird->center.x, p->x + PIPE_WIDTH));
    int top = pipe_top(p);
    double dy = fmax(0, fmin(bird->center.y - top, top + p->gap_height - bird->center.y));
    return dx * dx + dy * dy <= BIRD_RADIUS * BIRD_RADIUS;
}
