#include "model.h"
#include <math.h>
#include <stdlib.h>

static int new_gap(PipePool *pool)
{
    pool->random_state = pool->random_state * 1664525u + 1013904223u;
    /* Leave a visible pipe at each edge and room to turn inside every gap. */
    return 96 + (int)((pool->random_state >> 8) % (HEIGHT - GAP - 191));
}

bool pipes_create(PipePool *pool, uint32_t seed)
{
    pool->items = calloc(POOL_SIZE, sizeof *pool->items);
    if (!pool->items) return false;
    pool->capacity = POOL_SIZE;
    pool->random_state = seed;
    for (pool->count = 0; pool->count < pool->capacity; ++pool->count) {
        pool->items[pool->count] = (PipePair){
            .x = WIDTH * 0.75 + SPACING * pool->count, .gap_top = new_gap(pool)
        };
    }
    return true;
}

void pipes_destroy(PipePool *pool)
{
    free(pool->items);
    *pool = (PipePool){0};
}

void pipes_move(PipePool *pool, double distance)
{
    for (size_t i = 0; i < pool->count; ++i) {
        PipePair *p = &pool->items[i];
        p->x -= distance;
        if (p->x + PIPE_WIDTH < 0) {
            p->x += SPACING * pool->count;
            p->gap_top = new_gap(pool);
            p->scored = false;
        }
    }
}

bool pipes_hit(const PipePair *p, const Bird *bird)
{
    /* Nearest point on either rectangle, including its inside corners. */
    double dx = bird->center.x - fmax(p->x, fmin(bird->center.x, p->x + PIPE_WIDTH));
    double dy = fmax(0, fmin(bird->center.y - p->gap_top,
                             p->gap_top + GAP - bird->center.y));
    return dx * dx + dy * dy <= BIRD_RADIUS * BIRD_RADIUS;
}
