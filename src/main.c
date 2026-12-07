#include "flight.h"
#include "model.h"
#include "record.h"
#include "view.h"
#include "raylib.h"
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define FLIGHT_FILE "saved-flight.bin"

static int utc_day(void)
{
    time_t now = time(NULL);
    struct tm *utc = gmtime(&now);
    return utc ? (utc->tm_year + 1900) * 10000 + (utc->tm_mon + 1) * 100 + utc->tm_mday : 0;
}

static void record_path(char path[32], int day)
{
    if (day) snprintf(path, 32, "daily-%08d.txt", day);
    else snprintf(path, 32, "best-score.txt");
}

static void save_record(Game *game)
{
    if (!game->save_pending) return;
    char path[32];
    record_path(path, game->day);
    game->save_failed = !record_save(path, game->day ? game->daily_best : game->best);
    game->save_pending = false;
    if (game->save_failed) fprintf(stderr, "Could not write %s\n", path);
}

static void select_daily(Game *game, int day)
{
    char path[32];
    record_path(path, day);
    game_daily(game, day, record_load(path));
}

static bool restore(Game **game)
{
    Game *saved = flight_load(FLIGHT_FILE);
    if (!saved) return false;
    if (remove(FLIGHT_FILE) != 0) {
        game_destroy(saved);
        return false;
    }
    if (saved->best < (*game)->best) saved->best = (*game)->best;
    char path[32];
    record_path(path, saved->day);
    int disk_best = record_load(path);
    int *best = saved->day ? &saved->daily_best : &saved->best;
    if (*best < disk_best) *best = disk_best;
    saved->save_pending = *best > disk_best;
    game_destroy(*game);
    *game = saved;
    return true;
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
    bool has_save = access(FLIGHT_FILE, F_OK) == 0;
    const char *notice = NULL;
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        if (game->phase == READY && has_save && IsKeyPressed(KEY_L)) {
            if (restore(&game)) {
                has_save = false;
                notice = NULL;
            } else notice = "Could not open the saved flight.";
        } else if (game->phase == PAUSED && IsKeyPressed(KEY_S)) {
            if (flight_save(FLIGHT_FILE, game)) break;
            notice = "Could not save. Press S to retry.";
        } else if (game->phase == GAME_OVER) {
            notice = NULL;
            if (IsKeyPressed(KEY_C)) game_continue(game);
            else if (IsKeyPressed(KEY_R)) game_restart(&game);
        } else {
            if (game->phase == READY) {
                int today = utc_day();
                bool daily = IsKeyPressed(KEY_D) || (game->day && game->day != today);
                if (daily || IsKeyPressed(KEY_M)) {
                    game->save_pending |= game->save_failed;
                    save_record(game);
                    if (!game->save_failed) {
                        if (daily && today) select_daily(game, today);
                        else game_toggle_mode(game);
                    }
                }
            }
            if (IsKeyPressed(KEY_B)) game_buy_shield(game);
            game_frame(game, IsKeyPressed(KEY_SPACE), IsKeyPressed(KEY_P), GetFrameTime());
            if (game->phase == PLAYING) notice = NULL;
        }
        save_record(game);
        view_draw(game, has_save, notice);
    }
    game_update_record(game);
    game->save_pending |= game->save_failed;
    save_record(game);
    CloseWindow();
    game_destroy(game);
    return 0;
}
