#include "flight.h"
#include "record.h"
#include <stdio.h>
#include <string.h>

/* Version 1 targets the little-endian Linux amd64 release. Store values only.
   Keep the checksum outside the payload and check it before decoding. */
typedef struct {
    double x;
    int32_t top, height, coin_y, motion_tick, scored, taken;
} SavedPipe;

typedef struct {
    char format[8];
    double y, velocity, accumulator;
    uint32_t rng;
    int32_t mode, day, score, best, daily_best, coins, streak, grace, shield;
    int32_t continued, pending_flap, last_center, gate_cycle;
    SavedPipe pipes[POOL_SIZE];
} FlightData;

static uint32_t checksum(const FlightData *data)
{
    uint32_t hash = 2166136261u;
    const unsigned char *bytes = (const unsigned char *)data;
    for (size_t i = 0; i < sizeof *data; ++i)
        hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

bool flight_save(const char *path, const Game *g)
{
    if (g->phase != PAUSED) return false;
    FlightData d = {
        .format = "PIPER01", .y = g->bird.center.y, .velocity = g->bird.velocity,
        .accumulator = g->accumulator, .rng = g->pipes.random_state,
        .mode = g->mode, .day = g->day, .score = g->score, .best = g->best,
        .daily_best = g->daily_best, .coins = g->coins, .streak = g->streak,
        .grace = g->grace_ticks, .shield = g->shield, .continued = g->continued,
        .pending_flap = g->flap_pending, .last_center = g->pipes.last_center,
        .gate_cycle = g->pipes.gate_cycle
    };
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        const PipePair *p = &g->pipes.items[i];
        d.pipes[i] = (SavedPipe){p->x, p->gap_top, p->gap_height, p->coin_y,
                                  p->motion_tick, p->scored, p->coin_taken};
    }
    unsigned char bytes[sizeof d + sizeof(uint32_t)];
    uint32_t hash = checksum(&d);
    memcpy(bytes, &d, sizeof d);
    memcpy(bytes + sizeof d, &hash, sizeof hash);
    return atomic_write(path, bytes, sizeof bytes);
}

static bool bit(int32_t n) { return n == 0 || n == 1; }

static bool valid(const FlightData *d)
{
    if (memcmp(d->format, "PIPER01", 8) || !bit(d->mode) || !bit(d->shield) ||
        !bit(d->continued) || !bit(d->pending_flap) ||
        !(d->y >= BIRD_RADIUS && d->y <= HEIGHT - BIRD_RADIUS) ||
        !(d->velocity >= -315 && d->velocity <= 430) ||
        !(d->accumulator >= 0 && d->accumulator < STEP) ||
        d->score < 0 || d->best < 0 || d->daily_best < 0 || d->coins < 0 ||
        d->streak < 0 || d->streak >= STREAK_TARGET || d->grace < 0 || d->grace > SHIELD_GRACE ||
        d->last_center < 96 || d->last_center > HEIGHT - 96 ||
        d->gate_cycle < 0 || d->gate_cycle >= 4 ||
        (d->day && (d->mode != EXPERT || d->day < 19700101 || d->day > 99991231))) return false;
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        const SavedPipe *p = &d->pipes[i];
        if (!(p->x >= -PIPE_WIDTH && p->x <= WIDTH + SPACING * POOL_SIZE) ||
            p->height < 96 || p->height > 144 || p->top < 96 || p->top > HEIGHT - 96 - p->height ||
            p->coin_y < p->top || p->coin_y > p->top + p->height ||
            p->motion_tick < -1 || p->motion_tick >= GATE_PERIOD ||
            !bit(p->scored) || !bit(p->taken)) return false;
    }
    return true;
}

Game *flight_load(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    FlightData d;
    uint32_t hash;
    bool ok = fread(&d, sizeof d, 1, f) == 1 && fread(&hash, sizeof hash, 1, f) == 1 &&
              fgetc(f) == EOF && !ferror(f) && hash == checksum(&d) && valid(&d);
    fclose(f);
    if (!ok) return NULL;
    Game *g = game_create(d.rng, d.best);
    if (!g) return NULL;
    g->phase = PAUSED;
    g->bird.center.y = d.y;
    g->bird.velocity = d.velocity;
    g->accumulator = d.accumulator;
    g->pipes.random_state = d.rng;
    g->pipes.last_center = d.last_center;
    g->pipes.gate_cycle = d.gate_cycle;
    g->mode = d.mode;
    g->day = d.day;
    g->score = d.score;
    g->daily_best = d.daily_best;
    g->coins = d.coins;
    g->streak = d.streak;
    g->grace_ticks = d.grace;
    g->shield = d.shield;
    g->continued = d.continued;
    g->flap_pending = d.pending_flap;
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        const SavedPipe *p = &d.pipes[i];
        g->pipes.items[i] = (PipePair){.x = p->x, .gap_top = p->top, .gap_height = p->height,
            .coin_y = p->coin_y, .motion_tick = p->motion_tick, .scored = p->scored, .coin_taken = p->taken};
    }
    return g;
}
