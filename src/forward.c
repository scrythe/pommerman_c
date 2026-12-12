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
  // TODO: allow movement into bomb and handle that in a later stage
  if ((cell_item == ItemRigid) || (cell_item == ItemWood) ||
      (cell_item == ItemBomb)) {
    new_pos = current_pos;
  }
  return new_pos;
}

void step(GameState *game_state, Xorshift64State *xorshift64_state,
          Action agents_action[2]) {
  // ---------- handle flames ----------
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      if (game_state->flames[i * board_size + j] > 0) {
        game_state->flames[i * board_size + j] -= 1;
        // flame now gone
        if (game_state->flames[i * board_size + j] == 0) {
          Items item = game_state->items[i * board_size + j];
          game_state->items[i * board_size + j] = 0;

          game_state->board[i * board_size + j] = item;
          game_state->board[i * board_size + j] = item;
        } else {
          // NOTE: just draw after explosion, no need to update?
          // game_state->board[i * board_size + j] = ItemFlame;
        }
      }
    }
  }

  // ---------- handle agents ----------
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

  // handle bomb action
  // use bomb_pointer_grid for later when exploding bombs
  // pointer so it can be replaced from array (see later)
  bool bomb_bool_grid[total_board_cells] = {};
  Bomb *bomb_pointer_grid[total_board_cells] = {};
  for (u8 i = 0; i < game_state->bombs.len; i++) {
    Position bomb_position = game_state->bombs.ptr[i].position;
    bomb_bool_grid[bomb_position.row * board_size + bomb_position.col] = true;
    bomb_pointer_grid[bomb_position.row * board_size + bomb_position.col] =
        &game_state->bombs.ptr[i];
  }

  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_current_pos = agents_current_pos[agent_id].position;
    bool has_already_bomb = bomb_bool_grid[agent_current_pos.row * board_size +
                                           agent_current_pos.col];
    // TODO: also handle ammo
    if ((agents_action[agent_id] == ActionBomb) && !has_already_bomb) {
      game_state->bombs.ptr[game_state->bombs.len] = (Bomb){
          .position = agent_current_pos,
          .life = start_bomb_life,
          .blast_strength = start_blast_strength,
          .moving_direction = 0,
          .agent_owner = agent_id,
      };
      // maybe unnecessary since user will die anyway when it explodes due to
      // fire but whatever
      bomb_bool_grid[agent_current_pos.row * board_size +
                     agent_current_pos.col] = true;
      bomb_pointer_grid[agent_current_pos.row * board_size +
                        agent_current_pos.col] =
          &game_state->bombs.ptr[game_state->bombs.len];
      game_state->bombs.len += 1;
    }
  }

  // ---------- handle bombs ----------

  Bomb exploding_bombs_buf[max_bombs] = {};
  slice(Bomb) exploding_bombs = {exploding_bombs_buf, 0};

  for (u8 i = 0; i < game_state->bombs.len; i++) {
    game_state->bombs.ptr[i].life -= 1;
    // handle bomb explodes
    Bomb bomb = game_state->bombs.ptr[i];
    Position bomb_pos = bomb.position;
    // explode when bomb moves into flame
    // NOTE: bomb life not set to 0, unnecessary since it will be removed
    // anyway?
    bool in_flame =
        game_state->flames[bomb_pos.row * board_size + bomb_pos.col] > 0;
    bool is_exploding = (bomb.life == 0) || in_flame;

    if (is_exploding) {
      game_state->bombs.len -= 1;
      game_state->bombs.ptr[i] = game_state->bombs.ptr[game_state->bombs.len];
      // check bomb at i (i-1+1) (was last bomb in array before) at next loop
      // iteration
      i -= 1;

      exploding_bombs.ptr[exploding_bombs.len] = bomb;
      exploding_bombs.len += 1;
    }
  }

  // bombs (flames) can activate other bombs
  // continue until no bomb exploded
  // sorta while loop because len is inc when new bombs come
  for (u8 i = 0; i < exploding_bombs.len; i++) {
    Bomb exploding_bomb = exploding_bombs.ptr[i];
    Position exploding_bomb_pos = exploding_bomb.position;
    exploding_bombs.len -= 1;
    exploding_bombs.ptr[i] = exploding_bombs.ptr[exploding_bombs.len];
    // check bomb at i (i-1+1) (was last bomb in array before) at next loop
    // iteration
    i -= 1;
    bomb_bool_grid[exploding_bomb_pos.row * board_size +
                   exploding_bomb_pos.col] = false;

    game_state
        ->board[exploding_bomb_pos.row * board_size + exploding_bomb_pos.col] =
        ItemPassage;
    game_state
        ->flames[exploding_bomb_pos.row * board_size + exploding_bomb_pos.col] =
        start_flames_life;
    Vec2I8 bomb_fire_dirs[4] = {
        {1, 0},
        {-1, 0},
        {0, 1},
        {0, -1},
    };
    // wrong order at start but dc renaming
    for (u8 j = 0; j < 4; j++) {
      for (u8 i = 0; i < exploding_bomb.blast_strength; i++) {
        Position fire_pos = {
            .row = exploding_bomb_pos.row + i * bomb_fire_dirs[j].x,
            .col = exploding_bomb_pos.col + i * bomb_fire_dirs[j].y,
        };
        // skip outer loop
        if ((fire_pos.row >= board_size) || (fire_pos.col >= board_size))
          goto i_loop;
        Items board_item =
            game_state->board[fire_pos.row * board_size + fire_pos.col];
        // wood handled seperata
        if (board_item == ItemRigid)
          goto i_loop;
        // if ((fire_pos.row >= board_size) || (fire_pos.col >= board_size))
        //   goto i_loop;
        u8 flame_life =
            game_state->flames[fire_pos.row * board_size + fire_pos.col];
        // delete item if it already has flame that has ticked (new flame
        // will burn item later that previous flame reveals)
        // NOTE: item
        // array might differ when comparing with python? (not a problem for
        // observation_space since item array is not part of it)
        if ((flame_life > 0) && (flame_life < 3)) {
          game_state->items[fire_pos.row * board_size + fire_pos.col] = 0;
        }
        game_state->flames[fire_pos.row * board_size + fire_pos.col] =
            start_flames_life;
        game_state->board[fire_pos.row * board_size + fire_pos.col] =
            ItemFlames;

        // TODO: could load from bomb_pointer_grid instead and save load but
        // will prob need to handle some other stuff aswell
        if (bomb_bool_grid[fire_pos.row * board_size + fire_pos.col]) {
          Bomb *bomb_on_fire_cell =
              bomb_pointer_grid[fire_pos.row * board_size + fire_pos.col];
          exploding_bombs.ptr[exploding_bombs.len] = *bomb_on_fire_cell;
          exploding_bombs.len += 1;

          game_state->bombs.len -= 1;
          *bomb_on_fire_cell = game_state->bombs.ptr[game_state->bombs.len];
        }
        if (board_item == ItemWood)
          goto i_loop;
      }
    i_loop:
    }
  }

  // draw bombs
  for (u8 i = 0; i < game_state->bombs.len; i++) {
    Position bomb_position = game_state->bombs.ptr[i].position;
    game_state->board[bomb_position.row * board_size + bomb_position.col] =
        ItemBomb;
  }

  // draw agents
  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_new_pos = agents_new_pos[agent_id].position;
    game_state->agents[agent_id].position = agent_new_pos;
    game_state->board[agent_new_pos.row * board_size + agent_new_pos.col] =
        ItemAgent0 + agent_id;
  }
}
