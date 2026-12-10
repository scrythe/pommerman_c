#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
#include <string.h>
#include <time.h>
#include <x86intrin.h>

#define IS_MAIN
#include "base.c"
#include "profile.c"

#define board_size 11
#define total_board_cells (board_size * board_size)
#define max_ammo 10
#include "game.c"

#include "board.c"
#include "items.c"

void reset(GameState *game_state, Xorshift64State *xorshift64_state, u64 seed) {
  if (seed != 0)
    xorshift64_state->x = seed;
  make_board(game_state, xorshift64_state);
  make_items(game_state, xorshift64_state);
  memset(game_state->bombs, 0, max_bombs * sizeof(Bomb));
  memset(game_state->flames, 0, total_board_cells);
}

int main() {
  Xorshift64State xorshift64_state = {.x = 1242335};
  GameState game_state = {};
  reset(&game_state, &xorshift64_state, 0);
  print_state(&game_state);

  // profile_begin;
  // profile_end;
  return 0;
}
