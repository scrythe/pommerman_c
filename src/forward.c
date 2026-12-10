#include <stdbool.h>

Position calc_new_pos(GameState *game_state, Position current_pos,
                      Action agent_action) {
  Position new_pos = current_pos;
  switch (agent_action) {
  default:
    break;
  case ActionUp:
    new_pos.row -= 1;
    break;
  case ActionDown:
    new_pos.row += 1;
    break;
  case ActionLeft:
    new_pos.col -= 1;
    break;
  case ActionRight:
    new_pos.col += 1;
    break;
  }

  // bound check within board
  // negative numbers wrap around
  if (new_pos.row >= board_size || new_pos.col >= board_size) {
    new_pos = current_pos;
  }
  Items cell_item = game_state->board[new_pos.row * board_size + new_pos.col];
  if ((cell_item == ItemRigid) || (cell_item == ItemWood)) {
    new_pos = current_pos;
  }
  return new_pos;
}

void step(GameState *game_state, Xorshift64State *xorshift64_state,
          Action agents_action[2]) {
  PositionUnion agents_current_pos[2] = {
      {.position = game_state->agents[0].position},
      {.position = game_state->agents[1].position},
  };

  PositionUnion agents_new_pos[2] = {};
  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_current_pos = agents_current_pos[agent_id].position;
    game_state
        ->board[agent_current_pos.row * board_size + agent_current_pos.col] =
        ItemPassage;

    agents_new_pos[agent_id].position =
        calc_new_pos(game_state, agent_current_pos, agents_action[agent_id]);
  }

  // intersect
  if (agents_new_pos[0].key == agents_current_pos[1].key &&
      agents_new_pos[1].key == agents_current_pos[0].key) {
    agents_new_pos[0] = agents_current_pos[0];
    agents_new_pos[1] = agents_current_pos[1];
  }
  // both in same cell
  if (agents_new_pos[0].key == agents_new_pos[1].key) {
    agents_new_pos[0] = agents_current_pos[0];
    agents_new_pos[1] = agents_current_pos[1];
  }

  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_new_pos = agents_new_pos[agent_id].position;
    game_state->agents[agent_id].position = agent_new_pos;
    game_state->board[agent_new_pos.row * board_size + agent_new_pos.col] =
        ItemAgent0 + agent_id;
  }
}
