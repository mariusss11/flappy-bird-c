#include "view.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>

#define INK CLITERAL(Color){31, 60, 60, 255}
#define PAPER CLITERAL(Color){255, 246, 216, 255}
#define JADE CLITERAL(Color){57, 122, 105, 255}
#define FEATHER CLITERAL(Color){255, 192, 82, 255}

static void centered(const char *text, int y, int size, Color color)
{
    DrawText(text, (WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

static void cloud(int x, int y)
{
    Color mist = {230, 239, 212, 255};
    DrawRectangle(x, y, 92, 6, mist);
    DrawRectangle(x + 16, y - 7, 55, 7, mist);
    DrawRectangle(x + 30, y - 13, 29, 6, mist);
}

static void landscape(void)
{
    DrawRectangleGradientV(0, 0, WIDTH, HEIGHT,
        (Color){144, 207, 199, 255}, (Color){240, 233, 187, 255});
    DrawCircle(782, 130, 43, (Color){252, 228, 160, 255});
    cloud(64, 135); cloud(579, 95); cloud(805, 219);
    for (int x = 0; x < WIDTH; x += 4) {
        int far = (int)(398 + 24 * sin(x * .012) + 19 * cos(x * .023));
        int near = (int)(459 + 13 * cos(x * .018) + 22 * sin(x * .008));
        DrawRectangle(x, far, 4, HEIGHT - far, (Color){165, 197, 168, 255});
        DrawRectangle(x, near, 4, HEIGHT - near, (Color){125, 166, 142, 255});
    }
}

static void pipe_part(int x, int y, int h, bool upper)
{
    int cap_y = upper ? y + h - 16 : y;
    DrawRectangle(x, y, PIPE_WIDTH, h, INK);
    DrawRectangle(x + 3, y, PIPE_WIDTH - 6, h, JADE);
    DrawRectangle(x + 8, y, 7, h, (Color){119, 173, 139, 255});
    DrawRectangle(x, cap_y, PIPE_WIDTH, 16, INK);
    DrawRectangle(x + 3, cap_y + 3, PIPE_WIDTH - 6, 10, JADE);
    DrawRectangle(x + 7, cap_y + 5, PIPE_WIDTH - 14, 2, (Color){157, 194, 151, 255});
}

static void bird_at(int x, int y, int r)
{
    DrawCircle(x, y, r, INK);
    DrawCircle(x, y, r - 2, FEATHER);
    DrawCircle(x - r / 3, y + r / 4, r / 3, (Color){216, 127, 64, 255});
    DrawCircle(x + r / 3, y - r / 4, r / 4, PAPER);
    DrawCircle(x + r / 3 + 1, y - r / 4, r / 8 + 1, INK);
    DrawRectangle(x + r / 2, y + 1, r / 2, r / 4, INK);
}

void view_draw(const Game *game, bool has_save, const char *notice)
{
    char stats[96];
    BeginDrawing();
    ClearBackground(PAPER);
    landscape();
    for (size_t i = 0; i < game->pipes.count; ++i) {
        const PipePair *p = &game->pipes.items[i];
        int top = pipe_top(p), coin_y = pipe_coin_y(p);
        pipe_part((int)round(p->x), 0, top, true);
        pipe_part((int)round(p->x), top + p->gap_height,
                  HEIGHT - top - p->gap_height, false);
        if (p->motion_tick >= 0) {
            int x = (int)round(p->x) + PIPE_WIDTH / 2;
            DrawTriangle((Vector2){x,top - 14}, (Vector2){x - 6,top - 5}, (Vector2){x + 6,top - 5}, FEATHER);
        }
        if (!p->coin_taken) {
            int x = (int)round(p->x) + PIPE_WIDTH / 2;
            DrawCircle(x, coin_y, COIN_RADIUS, INK);
            DrawCircle(x, coin_y, COIN_RADIUS - 2, FEATHER);
            DrawRectangle(x - 1, coin_y - 3, 2, 6, PAPER);
        }
    }
    bird_at((int)game->bird.center.x, (int)round(game->bird.center.y), BIRD_RADIUS);
    if (game->shield || game->grace_ticks)
        DrawCircleLines((int)game->bird.center.x, (int)round(game->bird.center.y),
                        BIRD_RADIUS + 5, game->shield ? INK : PAPER);
    const char *mode = game->day ? "DAILY" : game->mode == EXPERT ? "EXPERT" : "CLASSIC";
    DrawRectangle(16, 16, 558, 51, INK);
    snprintf(stats, sizeof stats, "SCORE %d    %s %d    COINS %d",
             game->score, game->day ? "DAILY BEST" : "BEST",
             game->day ? game->daily_best : game->best, game->coins);
    DrawText(stats, 28, 23, MeasureText(stats, 16) > 534 ? 12 : 16, PAPER);
    snprintf(stats, sizeof stats, "STREAK %d/3     %s", game->streak,
             game->shield ? "SHIELD ARMED" : game->grace_ticks ? "SHIELD RECOVERY" : "B  Shield (2 coins)");
    DrawText(stats, 28, 46, 14, FEATHER);
    snprintf(stats, sizeof stats, "%s   LV %d    /    P  PAUSE", mode, game_level(game) + 1);
    DrawRectangle(WIDTH - 263, 16, 247, 32, INK);
    DrawText(stats, WIDTH - 250, 25, 15, PAPER);

    if (game->phase != PLAYING) {
        bool ready = game->phase == READY, paused = game->phase == PAUSED;
        DrawRectangle(218, 103, 532, 372, Fade(INK, .32f));
        DrawRectangle(214, 97, 532, 372, INK);
        DrawRectangle(218, 101, 524, 364, PAPER);
        DrawRectangle(242, 120, 476, 2, JADE);
        bird_at(WIDTH / 2, 148, 16);
        centered(ready ? "PIPER" : paused ? "PAUSED" : "FLIGHT OVER", 173, 42, INK);
        if (game->day)
            snprintf(stats, sizeof stats, "DAILY EXPERT   %04d-%02d-%02d   /   Best %d",
                     game->day / 10000, game->day / 100 % 100, game->day % 100, game->daily_best);
        else snprintf(stats, sizeof stats, "%s   /   Level %d", mode, game_level(game) + 1);
        centered(stats, 229, 17, JADE);
        if (ready) centered("M  Change mode      D  Daily challenge", 264, 18, INK);
        else {
            snprintf(stats, sizeof stats, "Score %d    /    Coins %d", game->score, game->coins);
            centered(stats, 264, MeasureText(stats, 20) > 486 ? 16 : 20, INK);
        }
        const char *button = "SPACE   Take off";
        bool available = true;
        if (paused) button = "P   Resume";
        else if (!ready) {
            available = !game->continued || game->coins >= CONTINUE_COST;
            if (!game->continued) button = "C   Continue free";
            else {
                snprintf(stats, sizeof stats, available ? "C   Continue for %d coins"
                                                        : "Continue needs %d coins", CONTINUE_COST);
                button = stats;
            }
        }
        DrawRectangle(304, 306, 352, 45, available ? INK : JADE);
        centered(button, 319, 20, PAPER);
        if (ready && has_save) centered("L   Resume saved flight", 371, 19, INK);
        else if (paused) centered(has_save ? "S   Replace saved flight and quit" : "S   Save flight and quit", 371, 19, INK);
        else if (!ready) centered("R   New flight from zero", 371, 19, INK);
        else centered("Space to flap   /   P to pause", 371, 16, INK);
        centered(notice ? notice : game->restart_failed ? "Memory unavailable. Press R to retry." :
                 game->save_failed ? "Best score saved in memory only." :
                 ready ? "Three coins in a row earn a bonus coin." : "Esc to quit", 423, 15, JADE);
    }
    EndDrawing();
}
