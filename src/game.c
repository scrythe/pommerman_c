#include "game.h"

void print_colored_ansi_cell(Color color) {
  printf("\033[48;2;%d;%d;%dm  \033[0m", color.r, color.g, color.b);
}

u64 xorshift64(Xorshift64State *rand_state) {
  u64 x = rand_state->x;
  x = x ^ (x << 13);
  x = x ^ (x >> 17);
  x = x ^ (x << 5);
  rand_state->x = x;
  return x;
}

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
