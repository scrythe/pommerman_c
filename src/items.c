#define num_items 20

void make_items(GameState *game_state, Xorshift64State *xorshift64_state) {
  memset(game_state->items, 0, total_board_cells);
  Position wood_cells_buf[total_board_cells] = {};
  slice(Position) wood_cells = {wood_cells_buf, 0};
  for (u8 i = 0; i < board_size; i++) {
    for (u8 j = 0; j < board_size; j++) {
      if (game_state->board[i * board_size + j] == ItemWood) {
        wood_cells.ptr[wood_cells.len] = (Position){i, j};
        wood_cells.len += 1;
      }
    }
  }
  for (u8 i = 0; i < num_items; i++) {
    u8 rand_wood_cell_i = xorshift64(xorshift64_state) % wood_cells.len;
    Position rand_wood_cell = wood_cells.ptr[rand_wood_cell_i];
    wood_cells.len -= 1;
    wood_cells.ptr[rand_wood_cell_i] = wood_cells.ptr[wood_cells.len];
    // items are 6, 7 or 8
    u8 rand_item = (xorshift64(xorshift64_state) % 3) + ItemExtraBomb;
    game_state->items[rand_wood_cell.row * board_size + rand_wood_cell.col] =
        rand_item;
  }
}
