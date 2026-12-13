#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
// #include "raylib.h"
#include "../vendor/raylib/include/raylib.h"
#include <string.h>
#include <sys/random.h>
#include <time.h>
#include <x86intrin.h>

#define IS_MAIN
#include "base.c"
#include "profile.c"

#define board_size 11
#define total_board_cells (board_size * board_size)
#include "game.c"

#include "board.c"
#include "items.c"

#include "forward.c"

void reset(GameState *game_state, Xorshift64State *xorshift64_state, u64 seed) {
  // memset(game_state, 0, sizeof(*game_state));
  if (seed != 0)
    xorshift64_state->x = seed;
  for (u8 i = 0; i < 2; i++) {
    game_state->agents[i] = (Agent){
        .position = {},
        .blast_strength = start_blast_strength,
        .ammo = 1,
        .is_alive = true,
        .can_kick = false,
    };
  }
  game_state->agents[0].position = (Position){1, 1};
  game_state->agents[1].position = (Position){board_size - 2, board_size - 2};
  make_board(game_state, xorshift64_state);
  make_items(game_state, xorshift64_state);
  // memset(game_state->bombs.ptr, 0, max_bombs * sizeof(Bomb));
  game_state->bombs.len = 0;
  memset(game_state->flames, 0, total_board_cells);
  game_state->steps_n = 0;
}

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

// Action get_action_1() {}

int main() {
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
    if (is_running) {
      if (IsKeyPressed(KEY_W)) {
        u8 i = 0;
      }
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
