#define _POSIX_C_SOURCE 200809L
#include "model.h"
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
        case 1: p->x = g->bird.center.x; g->bird.center.y = p->gap_top + GAP; break;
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
    p->x = g->bird.center.x - BIRD_RADIUS - PIPE_WIDTH + 3;
    g->bird.center.y = p->gap_top + GAP / 2;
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
        pipes_move(&g->pipes, 2);
        if (p->x > old_x) assert(!p->scored);
        assert(g->pipes.count == POOL_SIZE && g->pipes.capacity == POOL_SIZE);
        for (size_t j = 0; j < g->pipes.count; ++j) {
            PipePair a = g->pipes.items[j], b = g->pipes.items[(j+1) % POOL_SIZE];
            assert(a.gap_top >= 96 && a.gap_top + GAP <= HEIGHT - 96);
            assert(b.x-a.x == SPACING || b.x-a.x == -(POOL_SIZE-1)*SPACING);
        }
    }
    game_destroy(g);
    puts("PASS full clearance, exactly one point, recycle flags, spacing and gap bounds");
}

/* Steer with ordinary flap presses. No changes to physics or generated pipes. */
static void long_flight(void)
{
    Game *g = fresh();
    game_frame(g, true, false, STEP);
    for (int i = 0; i < 30000 && g->score < 60; ++i) {
        const PipePair *next = NULL;
        for (size_t j = 0; j < g->pipes.count; ++j) {
            const PipePair *p = &g->pipes.items[j];
            if (!p->scored && (!next || p->x < next->x)) next = p;
        }
        assert(next);
        bool flap = g->bird.center.y > next->gap_top + GAP / 2 + 20 && g->bird.velocity >= 0;
        game_frame(g, flap, false, STEP);
        assert(g->phase == PLAYING);
        int expected = g->score < 5 ? 180 : g->score < 10 ? 200 :
                       g->score < 15 ? 220 : g->score < 20 ? 240 : 260;
        assert(game_speed(g) == expected);
    }
    assert(g->score == 60);
    while (g->phase == PLAYING) tick(g);
    assert(g->save_pending && g->best == 60);
    assert(game_restart(&g));
    assert(g->score == 0 && game_speed(g) == 180 && g->best == 60);
    game_destroy(g);
    puts("PASS 60-point flight through generated pipes, all speed thresholds and cap");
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
    long_flight();
    records();
    return 0;
}
