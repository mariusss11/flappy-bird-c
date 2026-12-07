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

void view_draw(const Game *game)
{
    char stats[96];
    BeginDrawing();
    ClearBackground(PAPER);
    landscape();
    for (size_t i = 0; i < game->pipes.count; ++i) {
        const PipePair *p = &game->pipes.items[i];
        pipe_part((int)round(p->x), 0, p->gap_top, true);
        pipe_part((int)round(p->x), p->gap_top + GAP, HEIGHT - p->gap_top - GAP, false);
    }
    bird_at((int)game->bird.center.x, (int)round(game->bird.center.y), BIRD_RADIUS);
    DrawRectangle(16, 16, 238, 32, INK);
    snprintf(stats, sizeof stats, "SCORE %d    BEST %d", game->score, game->best);
    DrawText(stats, 27, 24, MeasureText(stats, 16) > 210 ? 10 : 16, PAPER);
    snprintf(stats, sizeof stats, "LV %d  |  P  PAUSE", game_level(game) + 1);
    DrawRectangle(WIDTH - 171, 16, 155, 32, INK);
    DrawText(stats, WIDTH - 161, 25, 15, PAPER);

    if (game->phase != PLAYING) {
        bool ready = game->phase == READY, paused = game->phase == PAUSED;
        DrawRectangle(280, 137, 408, 280, Fade(INK, .32f));
        DrawRectangle(276, 131, 408, 280, INK);
        DrawRectangle(280, 135, 400, 272, PAPER);
        DrawRectangle(300, 153, 360, 2, JADE);
        bird_at(WIDTH / 2, 186, 21);
        centered(ready ? "PIPER" : paused ? "PAUSED" : "FLIGHT OVER", 220, 46, INK);
        if (ready) centered("Flap through the pipe gaps.", 278, 19, INK);
        else if (paused) {
            snprintf(stats, sizeof stats, "Score %d    /    Level %d", game->score, game_level(game) + 1);
            centered(stats, 278, 19, INK);
        }
        else {
            snprintf(stats, sizeof stats, "Score %d    /    Best %d", game->score, game->best);
            centered(stats, 278, 19, INK);
        }
        DrawRectangle(324, 321, 312, 45, INK);
        centered(ready ? "SPACE   Take off" : paused ? "P   Resume" : "SPACE   Restart",
                 334, 20, PAPER);
        centered(game->restart_failed ? "Memory unavailable. Press Space to retry." :
                 game->save_failed ? "Best score saved in memory only." :
                 ready ? "Space to flap   /   P to pause" : "Esc to quit", 381, 15, JADE);
    }
    EndDrawing();
}
