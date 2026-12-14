#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
// #include "raylib.h"
#include "../vendor/raylib/include/raylib.h"
#include "dlfcn.h"
#include <string.h>
#include <sys/random.h>
#include <time.h>
#include <x86intrin.h>

// #define IS_MAIN
// #include "profile.c"
#ifdef BUILD_DEBUG
#include "base.c"
#include "game.h"
#include "sys/stat.h"
#else
#include "library.c"
#endif

#define board_size 11
#define total_board_cells (board_size * board_size)

typedef struct {
  KeyboardKey key;
  Action action;
} KeyBind;

KeyBind KeyBindsPlayer1[6] = {
    {KEY_W, ActionUp},    {KEY_S, ActionDown}, {KEY_A, ActionLeft},
    {KEY_D, ActionRight}, {KEY_Q, ActionBomb}, {KEY_E, ActionStop},
};

KeyBind KeyBindsPlayer2[6] = {
    {KEY_I, ActionUp},    {KEY_K, ActionDown}, {KEY_J, ActionLeft},
    {KEY_L, ActionRight}, {KEY_U, ActionBomb}, {KEY_O, ActionStop},
};

Action get_action_1() {
  for (u8 i = 0; i < 6; i++) {
    KeyBind keybind = KeyBindsPlayer1[i];
    if (IsKeyPressed(keybind.key)) {
      return keybind.action;
    }
  }
  return ActionNoAction;
}

Action get_action_2() {
  for (u8 i = 0; i < 6; i++) {
    KeyBind keybind = KeyBindsPlayer2[i];
    if (IsKeyPressed(keybind.key)) {
      return keybind.action;
    }
  }
  return ActionNoAction;
}

#ifdef BUILD_DEBUG
typedef struct {
  void *lib_handle;
  u64 last_change;
} Library;

void load_library(Library *library, __typeof__(reset) **reset,
                  __typeof__(step) **step) {
  struct stat stats;
  stat("build/library.so", &stats);
  u64 modified_time =
      stats.st_mtim.tv_sec * NANOSEC_PER_SEC + stats.st_mtim.tv_nsec;
  if (modified_time > library->last_change) {
    printf("reloaded\n");
    library->last_change = modified_time;
    if (library->lib_handle)
      dlclose(library->lib_handle);
    library->lib_handle = dlopen("build/library.so", RTLD_NOW);
    *reset = dlsym(library->lib_handle, "reset");
    *step = dlsym(library->lib_handle, "step");
  }
}
#endif

int main() {
#ifdef BUILD_DEBUG
  Library library = {};
  __typeof__(reset) *reset;
  __typeof__(step) *step;
  load_library(&library, &reset, &step);
#endif

  GameState game_state = {};
  game_state.bombs.ptr = game_state.bombs_buff;

  Xorshift64State xorshift64_state = {};
  // u64 seed = 113245234023;
  u64 seed = 0;
  getrandom(&seed, sizeof(seed), 0);

  reset(&game_state, &xorshift64_state, seed);

  u16 cell_size = 50;
  u16 screenWidth = cell_size * 11;
  u16 screenHeight = cell_size * 11;
  InitWindow(screenWidth, screenHeight, "pommerman");
  SetTargetFPS(15);

  bool is_running = true;
  Action agents_action[2] = {ActionNoAction, ActionNoAction};

  while (!WindowShouldClose()) {
#ifdef BUILD_DEBUG
    load_library(&library, &reset, &step);
#endif

    if (IsKeyPressed(KEY_R)) {
      is_running = true;
      reset(&game_state, &xorshift64_state, seed);
    }
    if (is_running) {
      if (agents_action[0] == ActionNoAction)
        agents_action[0] = get_action_1();
      if (agents_action[1] == ActionNoAction)
        agents_action[1] = get_action_2();

      if ((agents_action[0] != ActionNoAction) &&
          (agents_action[1] != ActionNoAction)) {
        step(&game_state, &xorshift64_state, agents_action);
        is_running =
            game_state.agents[0].is_alive & game_state.agents[1].is_alive;
        agents_action[0] = ActionNoAction;
        agents_action[1] = ActionNoAction;
      }
    }

    BeginDrawing();
    ClearBackground(BLACK);
    for (u8 i = 0; i < board_size; i++) {
      for (u8 j = 0; j < board_size; j++) {
        Items board_cell = game_state.board[i * board_size + j];
        Color color = ItemToColorMap[board_cell];
        DrawRectangle(cell_size * j, cell_size * i, cell_size, cell_size,
                      color);
      }
    }
    EndDrawing();
  }

  CloseWindow();
}
