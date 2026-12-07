#include "model.h"
#include "record.h"
#include "view.h"
#include "raylib.h"
#include <stdio.h>
#include <time.h>

typedef struct { bool action, pause; } Input;

static Input read_input(void)
{
    return (Input){IsKeyPressed(KEY_SPACE), IsKeyPressed(KEY_P)};
}

static void save_record(Game *game)
{
    if (!game->save_pending) return;
    game->save_failed = !record_save("best-score.txt", game->best);
    game->save_pending = false;
    if (game->save_failed) fputs("Could not write best-score.txt\n", stderr);
}

int main(void)
{
    Game *game = game_create((uint32_t)time(NULL), record_load("best-score.txt"));
    if (!game) {
        fputs("Cannot allocate game.\n", stderr);
        return 1;
    }
    InitWindow(WIDTH, HEIGHT, "Piper | Flap through the gaps");
    if (!IsWindowReady()) {
        game_destroy(game);
        return 1;
    }
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        Input input = read_input();
        if (game->phase == GAME_OVER && input.action) game_restart(&game);
        else game_frame(game, input.action, input.pause, GetFrameTime());
        save_record(game);
        view_draw(game);
    }
    if (game->score > game->best) {
        game->best = game->score;
        game->save_pending = true;
    }
    game->save_pending |= game->save_failed;
    save_record(game);
    CloseWindow();
    game_destroy(game);
    return 0;
}
