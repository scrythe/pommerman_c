void print_state(GameState *game_state) {
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      u8 cell = game_state->board[i * board_size + j];
      // printf("%c", ItemToAsciiMap[cell]);
      print_colored_ansi_cell(ItemToColorMap[cell]);
    }
    printf("\n");
  }
}

void lay_item_rand_position(GameState *game_state,
                            Xorshift64State *xorshift64_state,
                            slice(Position) * possible_wall_coords,
                            Items item) {
  u64 rand_pos_i = xorshift64(xorshift64_state) % possible_wall_coords->len;
  Position rand_position = possible_wall_coords->ptr[rand_pos_i];
  game_state->board[rand_position.row * board_size + rand_position.col] = item;
  game_state->board[rand_position.col * board_size + rand_position.row] = item;

  possible_wall_coords->len -= 1;
  possible_wall_coords->ptr[rand_pos_i] =
      possible_wall_coords->ptr[possible_wall_coords->len];
}

void print_seen_board(bool seen_cells_board[total_board_cells]) {
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      bool is_seen = seen_cells_board[i * board_size + j];
      if (is_seen) {
        print_colored_ansi_cell((RGBA){.r = 255, .g = 255, .b = 255});
      } else {
        print_colored_ansi_cell((RGBA){.r = 0, .g = 0, .b = 0});
      }
    }
    printf("\n");
  }
}

u8 flood_fill_dfs(GameState *game_state, Position start_pos) {
  // start pos is 1,1
  // must be connected to other agent 9,9, otherwise more than 4 inaccessible
  // passages

  bool seen_cells_board[total_board_cells] = {};
  Position flood_fill_stack_buf[2 * total_board_cells] = {start_pos};
  slice(Position) flood_fill_stack = {.ptr = flood_fill_stack_buf, .len = 1};
  while (flood_fill_stack.len > 0) {
    flood_fill_stack.len -= 1;
    Position current_cell_pos = flood_fill_stack.ptr[flood_fill_stack.len];
    // some checks already done before adding to list

    // check again because might have been seen since added
    bool seen_cell = seen_cells_board[current_cell_pos.row * board_size +
                                      current_cell_pos.col];
    if (seen_cell)
      continue;

    seen_cells_board[current_cell_pos.row * board_size + current_cell_pos.col] =
        true;

    Vec2I8 possible_next_positions_directions[4] = {
        {1, 0},
        {-1, 0},
        {0, 1},
        {0, -1},
    };
    for (u8 pos_i = 0; pos_i < 4; pos_i++) {
      Vec2I8 possible_next_pos_direction =
          possible_next_positions_directions[pos_i];
      Position possible_next_pos = (Position){
          .row = current_cell_pos.row + possible_next_pos_direction.x,
          .col = current_cell_pos.col + possible_next_pos_direction.y,
      };

      // unsigned so no need to check for negative
      if (possible_next_pos.row >= board_size ||
          possible_next_pos.col >= board_size)
        continue;
      bool seen_cell = seen_cells_board[possible_next_pos.row * board_size +
                                        possible_next_pos.col];
      // only if rigid, if wood then its potentially walkable
      bool is_not_walkable =
          game_state->board[possible_next_pos.row * board_size +
                            possible_next_pos.col] == ItemRigid;
      if (is_not_walkable || seen_cell)
        continue;
      flood_fill_stack.ptr[flood_fill_stack.len] = possible_next_pos;
      flood_fill_stack.len += 1;
    }
  }
  u8 unaccessible_cells_n = 0;
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      bool is_inaccessible_passage =
          !seen_cells_board[i * board_size + j] &
          (game_state->board[i * board_size + j] == ItemPassage);
      unaccessible_cells_n += is_inaccessible_passage;
    }
  }
  // printf("%d\n", unaccessible_cells_n);
  // print_state(game_state);
  // print_seen_board(seen_cells_board);
  return unaccessible_cells_n;
}

// TODO: maybe num_rigid and num_wood not constant?
#define num_rigid 36
#define num_wood 36
void make_board(GameState *game_state, Xorshift64State *xorshift64_state) {
  u8 unaccessible_cells_n = 5;
  while (unaccessible_cells_n > 4) {
    memset(game_state->board, ItemPassage, total_board_cells);

    Position agent0_pos = {.row = 1, .col = 1};
    game_state->agents[0].position = agent0_pos;
    game_state->board[agent0_pos.row * board_size + agent0_pos.col] =
        ItemAgent0;

    Position agent1_pos = {.row = board_size - 2, .col = board_size - 2};
    game_state->agents[1].position = agent1_pos;
    game_state->board[agent1_pos.row * board_size + agent1_pos.col] =
        ItemAgent1;

    // ----------

    Position possible_wall_coords_buf[total_board_cells] = {};
    slice(Position)
        possible_wall_coords = {.ptr = possible_wall_coords_buf, .len = 0};

    for (u8 row = 0; row < board_size; row++) {
      for (u8 col = 0; col < board_size; col++) {
        // walls are mirroed, so save complexity and operations by discarding
        // [x, y] and [y, x] by just having [x, y] in list and duplicating it
        if (row > col)
          continue;

        // no diagonal wall
        if (row == col)
          continue;

        // same or near agent (right or below agent0, left or above agent1)
        Position agent_pos = game_state->agents[0].position;
        // (1, 1..=3)
        bool same_col_as_agent =
            (col >= agent_pos.row) && (col <= agent_pos.row + 2);
        if (((agent_pos.row == row) && same_col_as_agent))
          continue;

        // agent1
        agent_pos = game_state->agents[1].position;
        // (7..=9, 9)
        bool same_row_as_agent =
            (row <= agent_pos.row) && (row >= agent_pos.row - 2);
        if ((same_row_as_agent && (agent_pos.col == col)))
          continue;

        // ----------

        possible_wall_coords.ptr[possible_wall_coords.len] = (Position){
            .row = row,
            .col = col,
        };
        possible_wall_coords.len += 1;
      }
    }

    for (u8 i = 0; i < num_rigid / 2; i++) {
      lay_item_rand_position(game_state, xorshift64_state,
                             &possible_wall_coords, ItemRigid);
    }
    for (u8 i = 0; i < num_wood / 2; i++) {
      lay_item_rand_position(game_state, xorshift64_state,
                             &possible_wall_coords, ItemWood);
    }
    unaccessible_cells_n =
        flood_fill_dfs(game_state, (Position){.row = 1, .col = 1});
  }
}
