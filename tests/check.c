#define _POSIX_C_SOURCE 200809L
#include "model.h"
#include "flight.h"
#include "record.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Game *fresh(void)
{
    Game *g = game_create(42, 0);
    assert(g);
    return g;
}

static void tick(Game *g)
{
    game_frame(g, false, false, STEP);
}

static void movement(void)
{
    Game *g = fresh();
    game_frame(g, false, false, 2);
    assert(g->phase == READY && g->bird.velocity == 0);
    game_frame(g, true, false, STEP / 2);
    assert(g->flap_pending);
    game_frame(g, false, false, STEP / 2);
    assert(g->phase == PLAYING && g->bird.velocity < -300);
    double initial = g->bird.velocity;
    for (int i = 0; i < 45; ++i) tick(g);
    assert(g->bird.velocity > 0 && g->bird.velocity > initial);
    game_frame(g, false, false, STEP / 2);
    double y = g->bird.center.y, v = g->bird.velocity;
    double x = g->pipes.items[0].x, timer = g->accumulator;
    game_frame(g, false, true, STEP);
    game_frame(g, true, false, 10);
    assert(g->phase == PAUSED);
    game_frame(g, false, true, 10);
    assert(g->phase == PLAYING && !g->flap_pending && g->bird.center.y == y);
    assert(g->bird.velocity == v && g->pipes.items[0].x == x && g->accumulator == timer);
    g->bird.velocity = 429;
    tick(g);
    assert(g->bird.velocity == 430 && g->bird.center.y > y);
    game_destroy(g);
    puts("PASS ready, buffered press, gravity, terminal speed and pause continuity");
}

static void collisions_and_reset(void)
{
    Game *g = fresh();
    for (int i = 0; i < 400; ++i) {
        assert(g->phase == READY && g->score == 0 && g->bird.center.y == HEIGHT / 2);
        assert(g->accumulator == 0 && !g->flap_pending && g->bird.velocity == 0);
        for (size_t j = 0; j < g->pipes.count; ++j) {
            assert(!g->pipes.items[j].scored);
            assert(g->pipes.items[j].x == WIDTH * .75 + SPACING * j);
        }
        g->phase = PLAYING;
        PipePair *p = &g->pipes.items[0];
        switch (i % 4) {
        case 0: p->x = g->bird.center.x; g->bird.center.y = p->gap_top; break;
        case 1: p->x = g->bird.center.x; g->bird.center.y = p->gap_top + p->gap_height; break;
        case 2: g->bird.center.y = BIRD_RADIUS; g->bird.velocity = -40; break;
        case 3: g->bird.center.y = HEIGHT - BIRD_RADIUS; break;
        }
        tick(g);
        assert(g->phase == GAME_OVER && g->score == 0);
        double y = g->bird.center.y;
        tick(g);
        assert(g->bird.center.y == y && g->phase == GAME_OVER);
        assert(game_restart(&g));
    }
    game_destroy(g);
    puts("PASS both pipes, both boundaries, no collision point and 400 restarts");
}

static void scoring(void)
{
    Game *g = fresh();
    g->phase = PLAYING;
    PipePair *p = &g->pipes.items[0];
    p->x = g->bird.center.x - BIRD_RADIUS - PIPE_WIDTH + 2 * game_speed(g) * STEP;
    g->bird.center.y = p->gap_top + p->gap_height / 2;
    tick(g); tick(g);
    assert(g->score == 0);
    tick(g);
    assert(g->score == 1 && p->scored);
    tick(g);
    assert(g->score == 1);
    assert(game_restart(&g));
    p = &g->pipes.items[0];
    for (int i = 0; i < 20000; ++i) {
        double old_x = p->x;
        p->scored = true;
        pipes_move(&g->pipes, 2, game_gap(g), false);
        if (p->x > old_x) assert(!p->scored);
        assert(g->pipes.count == POOL_SIZE && g->pipes.capacity == POOL_SIZE);
        for (size_t j = 0; j < g->pipes.count; ++j) {
            PipePair a = g->pipes.items[j], b = g->pipes.items[(j+1) % POOL_SIZE];
            assert(a.gap_top >= 96 && a.gap_top + a.gap_height <= HEIGHT - 96);
            assert(b.x-a.x == SPACING || b.x-a.x == -(POOL_SIZE-1)*SPACING);
        }
    }
    game_destroy(g);
    puts("PASS full clearance, exactly one point, recycle flags, spacing and gap bounds");
}

/* Steer with ordinary flap presses. No changes to physics or generated pipes. */
static void long_flight(Difficulty mode)
{
    Game *g = fresh();
    if (mode == EXPERT) game_toggle_mode(g);
    game_frame(g, true, false, STEP);
    for (int i = 0; i < 30000 && g->score < 60; ++i) {
        const PipePair *next = NULL;
        for (size_t j = 0; j < g->pipes.count; ++j) {
            const PipePair *p = &g->pipes.items[j];
            if (!p->scored && (!next || p->x < next->x)) next = p;
        }
        assert(next);
        double target = pipe_top(next) + next->gap_height / 2 + 24;
        bool flap = g->bird.center.y > target &&
                    (g->bird.velocity >= 0 || (g->bird.center.y > target + 40 && g->bird.velocity > -200));
        game_frame(g, flap, false, STEP);
        assert(g->phase == PLAYING);
        int base = mode == EXPERT ? 225 : 195;
        int expected = base + 15 * (g->score < 20 ? g->score / 5 : 4);
        assert(game_speed(g) == expected);
    }
    assert(g->score == 60);
    while (g->phase == PLAYING) tick(g);
    assert(g->save_pending && g->best == 60);
    assert(game_restart(&g));
    assert(g->score == 0 && game_speed(g) == (mode == EXPERT ? 225 : 195) && g->best == 60);
    game_destroy(g);
    puts("PASS 60-point flight through generated pipes, all speed thresholds and cap");
}

static void coins_and_continues(void)
{
    Game *g = fresh();
    game_toggle_mode(g);
    assert(g->mode == EXPERT && g->pipes.items[0].gap_height == 120);
    g->phase = PLAYING;
    game_toggle_mode(g);
    assert(g->mode == EXPERT && !game_continue(g));
    PipePair *p = &g->pipes.items[0];
    p->x = g->bird.center.x - PIPE_WIDTH / 2;
    g->bird.center.y = p->coin_y;
    tick(g);
    tick(g);
    assert(p->coin_taken && g->coins == 1 && g->score == 0);
    p->x = -PIPE_WIDTH;
    tick(g);
    assert(!p->coin_taken && g->coins == 1);
    g->score = 12;
    g->bird.center.y = HEIGHT;
    tick(g);
    game_frame(g, true, false, 1);
    assert(g->phase == GAME_OVER && g->score == 12);
    assert(game_continue(g));
    assert(g->phase == PLAYING && g->continued && g->coins == 1 && g->score == 12);
    assert(g->bird.center.y == HEIGHT / 2 && g->pipes.items[0].x == WIDTH * .75);
    assert(g->pipes.items[0].gap_height == 108);
    tick(g);
    assert(g->bird.velocity < 0);
    g->bird.center.y = HEIGHT;
    tick(g);
    assert(!game_continue(g) && g->coins == 1 && g->phase == GAME_OVER);
    g->coins = CONTINUE_COST + 1;
    assert(game_continue(g) && g->coins == 1 && g->score == 12 && g->best == 12);
    assert(game_restart(&g));
    assert(!g->continued && g->coins == 0 && g->score == 0 && g->mode == EXPERT && g->best == 12);
    game_destroy(g);
    puts("PASS coin pickup, recycling, game-over input, free and paid continues, and new flight");
}

static void rewards_and_shields(void)
{
    Game *g = fresh();
    assert(!game_buy_shield(g));
    g->phase = PLAYING;
    assert(!game_buy_shield(g));
    PipePair *p = &g->pipes.items[0];
    for (int i = 0; i < STREAK_TARGET; ++i) {
        p = &g->pipes.items[i];
        p->x = g->bird.center.x - PIPE_WIDTH / 2;
        g->bird.center.y = pipe_coin_y(p);
        tick(g);
        assert(p->coin_taken && g->streak == (i + 1) % 3);
        p->x = 0;
        tick(g);
    }
    assert(g->coins == 4 && g->score == 3);
    g->streak = 2;
    g->pipes.items[3].x = 0;
    tick(g);
    assert(g->streak == 0 && g->coins == 4);
    assert(game_buy_shield(g) && !game_buy_shield(g) && g->coins == 2);
    p->x = g->bird.center.x;
    g->bird.center.y = p->gap_top;
    tick(g);
    assert(g->phase == PLAYING && !g->shield && g->grace_ticks == SHIELD_GRACE);
    assert(!pipes_hit(p, &g->bird));
    game_frame(g, false, true, 1);
    tick(g);
    assert(!game_buy_shield(g) && g->grace_ticks == SHIELD_GRACE);
    game_frame(g, false, true, 1);
    g->bird.center.y = HEIGHT;
    tick(g);
    assert(g->phase == PLAYING && g->bird.center.y < HEIGHT - BIRD_RADIUS);
    while (g->grace_ticks) tick(g);
    g->bird.center.y = HEIGHT;
    tick(g);
    assert(g->phase == GAME_OVER);
    game_destroy(g);
    puts("PASS consecutive pickups, missed coin, single-use shield, safe recovery and expiry");
}

static void daily_and_gates(void)
{
    Game *a = fresh(), *b = game_create(123, 17);
    assert(b);
    game_daily(a, 20261207, 0);
    game_daily(b, 20261207, 9);
    assert(a->mode == EXPERT && a->pipes.random_state == b->pipes.random_state);
    uint32_t initial = a->pipes.random_state;
    int first = a->pipes.items[0].gap_top;
    game_daily(a, 20261208, 0);
    assert(a->pipes.random_state != initial);
    game_daily(a, 20261207, 0);
    assert(a->pipes.items[0].gap_top == first);
    a->phase = b->phase = GAME_OVER;
    a->score = b->score = 12;
    b->pipes.random_state ^= 129u;
    game_update_record(b);
    assert(b->daily_best == 12 && b->best == 17);
    assert(game_continue(a) && game_continue(b));
    assert(a->pipes.random_state == b->pipes.random_state);
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        assert(a->pipes.items[i].gap_top == b->pipes.items[i].gap_top);
        assert((a->pipes.items[i].motion_tick >= 0) == (i == 3));
    }
    PipePair *p = &a->pipes.items[3];
    for (int i = 0; i < GATE_PERIOD / 4; ++i) pipes_move(&a->pipes, 0, game_gap(a), true);
    assert(pipe_top(p) == p->gap_top + 16 && pipe_coin_y(p) == p->coin_y + 16);
    Bird probe = {.center = {p->x + PIPE_WIDTH / 2, p->gap_top + BIRD_RADIUS + 1}};
    assert(pipes_hit(p, &probe));
    game_frame(a, false, true, 0);
    tick(a);
    assert(p->motion_tick == GATE_PERIOD / 4);
    assert(game_restart(&a) && a->day == 20261207 && a->pipes.random_state == initial);
    game_toggle_mode(a);
    assert(!a->day && a->mode == CLASSIC);
    game_destroy(a);
    game_destroy(b);
    puts("PASS UTC course seeds, daily records and retries, deterministic continues and moving hitboxes");
}

static void same_flight(const Game *a, const Game *b)
{
    assert(a->phase == b->phase && a->bird.center.y == b->bird.center.y &&
           a->bird.velocity == b->bird.velocity && a->score == b->score && a->mode == b->mode &&
           a->day == b->day && a->best == b->best && a->daily_best == b->daily_best &&
           a->coins == b->coins && a->shield == b->shield && a->streak == b->streak &&
           a->grace_ticks == b->grace_ticks && a->continued == b->continued &&
           a->flap_pending == b->flap_pending && a->accumulator == b->accumulator &&
           a->pipes.random_state == b->pipes.random_state && a->pipes.last_center == b->pipes.last_center &&
           a->pipes.gate_cycle == b->pipes.gate_cycle);
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        const PipePair *p = &a->pipes.items[i], *q = &b->pipes.items[i];
        assert(p->x == q->x && p->gap_top == q->gap_top && p->gap_height == q->gap_height &&
               p->motion_tick == q->motion_tick && p->coin_y == q->coin_y &&
               p->scored == q->scored && p->coin_taken == q->coin_taken);
    }
}

static void saved_flights(void)
{
    char dir[] = "/tmp/piper-flight-XXXXXX", path[128];
    assert(mkdtemp(dir));
    snprintf(path, sizeof path, "%s/flight", dir);
    assert(!flight_load(path));
    Game *g = fresh();
    game_daily(g, 20261207, 19);
    g->score = 12;
    g->phase = GAME_OVER;
    assert(game_continue(g));
    g->coins = 8;
    assert(game_buy_shield(g));
    g->streak = 2;
    g->grace_ticks = 9;
    g->pipes.items[0].coin_taken = true;
    g->pipes.items[0].scored = true;
    g->pipes.items[0].x = -PIPE_WIDTH + 3;
    tick(g);
    game_frame(g, true, false, STEP / 2);
    assert(!flight_save(path, g));
    game_frame(g, false, true, 0);
    assert(flight_save(path, g) && !flight_save(dir, g));
    Game *restored = flight_load(path);
    assert(restored && restored->phase == PAUSED);
    same_flight(g, restored);
    game_frame(restored, false, true, 4);
    game_frame(g, false, true, 0);
    for (int i = 0; i < 300; ++i) {
        bool flap = i % 51 == 0;
        game_frame(restored, flap, false, STEP);
        game_frame(g, flap, false, STEP);
        same_flight(g, restored);
    }
    FILE *f = fopen(path, "r+b");
    assert(f && fseek(f, 8, SEEK_SET) == 0);
    int byte = fgetc(f);
    assert(byte != EOF && fseek(f, -1, SEEK_CUR) == 0 && fputc(byte ^ 1, f) != EOF && fclose(f) == 0);
    assert(!flight_load(path));
    assert(truncate(path, 5) == 0 && !flight_load(path));
    assert(unlink(path) == 0 && rmdir(dir) == 0);
    game_destroy(restored);
    game_destroy(g);
    puts("PASS paused snapshot, exact replay across recycling, failed write, corrupt and truncated saves");
}

static void records(void)
{
    char dir[] = "/tmp/piper-check-XXXXXX", path[128];
    assert(mkdtemp(dir));
    snprintf(path, sizeof path, "%s/score", dir);
    assert(record_load(path) == 0);
    const char *bad[] = {"", "-5", "23x", "13\n2", "999999999999999999999"};
    for (size_t i = 0; i < sizeof bad / sizeof *bad; ++i) {
        FILE *f = fopen(path, "w");
        assert(f && fputs(bad[i], f) >= 0 && fclose(f) == 0);
        assert(record_load(path) == 0);
    }
    assert(record_save(path, 60));
    Game *reopened = game_create(2, record_load(path));
    assert(reopened && reopened->best == 60);
    assert(!record_save(dir, 90) && record_load(path) == 60);
    game_destroy(reopened);
    assert(unlink(path) == 0 && rmdir(dir) == 0);
    puts("PASS missing, malformed, overflow, saved, reloaded and failed-write records");
}

int main(void)
{
    movement();
    collisions_and_reset();
    scoring();
    long_flight(CLASSIC);
    long_flight(EXPERT);
    coins_and_continues();
    rewards_and_shields();
    daily_and_gates();
    saved_flights();
    records();
    return 0;
}
