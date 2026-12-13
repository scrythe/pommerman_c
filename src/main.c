#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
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

int main() {
  GameState game_state = {};
  game_state.bombs.ptr = game_state.bombs_buff;

  Xorshift64State xorshift64_state = {};
  u64 seed = 0;
  getrandom(&seed, sizeof(seed), 0);

  reset(&game_state, &xorshift64_state, seed);

  Action agents_action_buff[2] = {};
  slice(Action) agents_action = {agents_action_buff, 0};
  print_state(&game_state);
  bool is_running = true;
  while (is_running) {
    while (agents_action.len < 2) {
      switch (getchar()) {
      default:
        break;
      case EOF:
        goto done;
      case ' ': {
        agents_action.ptr[agents_action.len] = ActionStop;
        agents_action.len += 1;
      } break;
      case 'b': {
        agents_action.ptr[agents_action.len] = ActionBomb;
        agents_action.len += 1;
      } break;
      case 'w': {
        agents_action.ptr[agents_action.len] = ActionUp;
        agents_action.len += 1;
      } break;
      case 's': {
        agents_action.ptr[agents_action.len] = ActionDown;
        agents_action.len += 1;
      } break;
      case 'a': {
        agents_action.ptr[agents_action.len] = ActionLeft;
        agents_action.len += 1;
      } break;
      case 'd': {
        agents_action.ptr[agents_action.len] = ActionRight;
        agents_action.len += 1;
      } break;
      }
    }

    agents_action.len = 0;
    printf("new_state\n");
    step(&game_state, &xorshift64_state,
         (Action[2]){agents_action.ptr[0], agents_action.ptr[1]});
    print_state(&game_state);
    is_running = game_state.agents[0].is_alive & game_state.agents[1].is_alive;
  }

  // profile_begin;
  // profile_end;
done:
  return 0;
}
