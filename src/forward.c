#include <stdbool.h>

Position calc_new_pos(GameState *game_state, Position current_pos,
                      Action agent_action, bool can_kick) {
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
  // NOTE: agent0 places bomb, next step agent0 moves away and agent1 moves to
  // agent0 old pos that has bomb on it, this shouldn't be allowed (since bomb
  // on cell)

  if ((cell_item == ItemRigid) || (cell_item == ItemWood) ||
      (!can_kick && (cell_item == ItemBomb))) {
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

  slice(Position) bombs_new_pos = {
      .ptr = (Position[max_bombs]){},
      .len = game_state->bombs.len,
  };

  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_current_pos = agents_current_pos[agent_id].position;
    game_state
        ->board[agent_current_pos.row * board_size + agent_current_pos.col] =
        ItemPassage;

    agents_new_pos[agent_id].position =
        calc_new_pos(game_state, agent_current_pos, agents_action[agent_id],
                     game_state->agents[agent_id].can_kick);
  }

  for (u8 i = 0; i < game_state->bombs.len; i++) {
    bombs_new_pos.ptr[i] =
        calc_new_pos(game_state, game_state->bombs.ptr[i].position,
                     game_state->bombs.ptr[i].moving_direction, false);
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

  // ---------- update movement and pickup item ----------
  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_pos = agents_new_pos[agent_id].position;
    game_state->agents[agent_id].position = agent_pos;
    Items board_item =
        game_state->board[agent_pos.row * board_size + agent_pos.col];
    switch (board_item) {
    default:
      break;
    case ItemExtraBomb:
      game_state->agents[agent_id].ammo =
          min(game_state->agents[agent_id].ammo + 1, max_ammo);
      break;
    case ItemIncrRange:
      game_state->agents[agent_id].blast_strength = min(
          game_state->agents[agent_id].blast_strength + 1, max_blast_strength);
      ;
      break;
    case ItemKick:
      game_state->agents[agent_id].can_kick = true;
      break;
    }
  }

  // ---------- handle bomb action ----------
  // use bomb_index_grid for later when exploding bombs
  // index so it can be replaced from array (see later)
  // TODO: index+1 so0 means no bomb
  u8 bomb_index_grid[total_board_cells] = {};
  for (u8 i = 0; i < game_state->bombs.len; i++) {
    Position bomb_position = game_state->bombs.ptr[i].position;
    bomb_index_grid[bomb_position.row * board_size + bomb_position.col] = i + 1;
  }

  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_current_pos = agents_current_pos[agent_id].position;
    bool has_already_bomb = bomb_index_grid[agent_current_pos.row * board_size +
                                            agent_current_pos.col];
    // TODO: also handle ammo
    if ((agents_action[agent_id] == ActionBomb) && !has_already_bomb &&
        game_state->agents[agent_id].ammo > 0) {
      game_state->bombs.ptr[game_state->bombs.len] = (Bomb){
          .position = agent_current_pos,
          .life = start_bomb_life + 1,
          .blast_strength = game_state->agents[agent_id].blast_strength,
          .moving_direction = ActionStop,
          .agent_owner = agent_id,
      };
      game_state->bombs.len += 1;
      // inc before so its index+1
      // maybe unnecessary since user will die anyway when it explodes due to
      // fire but whatever
      bomb_index_grid[agent_current_pos.row * board_size +
                      agent_current_pos.col] = game_state->bombs.len;
      game_state->agents[agent_id].ammo -= 1;
    }
  }

  // ---------- handle bombs explosion ----------
  slice(u8) exploding_bombs = {
      .ptr = (u8[max_bombs]){},
      .len = 0,
  };

  // bombs removed at end so that exploding_bombs indexes point to correct bomb
  // includes bombs that are "exploding"
  //
  // bit misleading maybe, but its to avoid having two bombs in
  // exploding_bombs list (e.g. bombs a and b get added, in chain reaction
  // loop, bomb a activates b and now b is in loop twice, so just check if b
  // is exploded beforehand instead)
  bool exploded_bombs[max_bombs] = {};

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
      exploding_bombs.ptr[exploding_bombs.len] = i;
      exploding_bombs.len += 1;
      exploded_bombs[i] = true;
    }
  }

  // bombs (flames) can activate other bombs
  // continue until no bomb exploded
  // sorta while loop because len is inc when new bombs come

  // NOTE: flames added at end, so that two bombs exploding together does not
  // break past wood (flame breaks wood, another bomb can now blow up past wood,
  // not wanted behaviour)

  for (u8 i = 0; i < exploding_bombs.len; i++) {
    u8 exploding_bomb_i = exploding_bombs.ptr[i];
    Bomb exploding_bomb = game_state->bombs.ptr[exploding_bomb_i];
    Position exploding_bomb_pos = exploding_bomb.position;
    exploding_bombs.len -= 1;
    exploding_bombs.ptr[i] = exploding_bombs.ptr[exploding_bombs.len];
    // check bomb at i (i-1+1) (was last bomb in array before) at next loop
    // iteration
    i -= 1;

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
        // game_state->board[fire_pos.row * board_size + fire_pos.col] =
        //     ItemFlames;

        // zero when nonexistant
        u8 bomb_on_fire_cell_i =
            bomb_index_grid[fire_pos.row * board_size + fire_pos.col];
        if (bomb_on_fire_cell_i) {
          bomb_on_fire_cell_i -= 1;

          // bomb already processed/"exploded"
          if (exploded_bombs[bomb_on_fire_cell_i])
            continue;

          exploded_bombs[bomb_on_fire_cell_i] = true;

          // Bomb bomb_on_fire_cell =
          // game_state->bombs.ptr[bomb_on_fire_cell_i];

          exploding_bombs.ptr[exploding_bombs.len] = bomb_on_fire_cell_i;
          exploding_bombs.len += 1;
        }
        if (board_item == ItemWood)
          goto i_loop;
      }
    i_loop:;
    }
  }

  // remove bombs that exploded
  u8 w = 0;
  for (u8 r = 0; r < game_state->bombs.len; r++) {
    if (!exploded_bombs[r]) {
      game_state->bombs.ptr[w] = game_state->bombs.ptr[r];
      w += 1;
    } else {
      u8 agent_id = game_state->bombs.ptr[r].agent_owner;
      game_state->agents[agent_id].ammo =
          min(game_state->agents[agent_id].ammo + 1, max_ammo);
    }
  }
  game_state->bombs.len = w;

  //  draw flames
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      if (game_state->flames[i * board_size + j])
        game_state->board[i * board_size + j] = ItemFlames;
    }
  }

  // draw bombs
  for (u8 i = 0; i < game_state->bombs.len; i++) {
    Position bomb_position = game_state->bombs.ptr[i].position;
    game_state->board[bomb_position.row * board_size + bomb_position.col] =
        ItemBomb;
  }

  // draw agents or kill when on flame
  for (u8 agent_id = 0; agent_id < 2; agent_id++) {
    Position agent_pos = game_state->agents[agent_id].position;
    if (game_state->flames[agent_pos.row * board_size + agent_pos.col])
      game_state->agents[agent_id].is_alive = false;
    else
      game_state->board[agent_pos.row * board_size + agent_pos.col] =
          ItemAgent0 + agent_id;
  }
}
