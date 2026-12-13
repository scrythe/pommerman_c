typedef struct {
  u8 row;
  u8 col;
} Position;

typedef union {
  Position position;
  u16 key;
} PositionUnion;

create_slice_type(Position);

typedef struct {
  Position position;
  u8 blast_strength;
  u8 ammo;
  bool is_alive;
  bool can_kick;
} Agent;

typedef struct {
  Position position;
  u8 life;
  u8 blast_strength;
  u8 moving_direction;
  u8 agent_owner;
} Bomb;

create_slice_type(Bomb);

#define max_ammo 10
#define max_blast_strength 10
// only 20 inc ammo in game, so max 22 bombs
// might even be lower
#define max_bombs (2 * (max_ammo + 1))

#define start_blast_strength 2
#define start_bomb_life 9
#define start_flames_life 3

typedef enum : u8 {
  ItemPassage = 0,
  ItemRigid = 1,
  ItemWood = 2,
  ItemBomb = 3,
  ItemFlames = 4,
  ItemExtraBomb = 6,
  ItemIncrRange = 7,
  ItemKick = 8,
  ItemAgent0 = 10,
  ItemAgent1 = 11,
} Items;

typedef struct {
  Agent agents[2];
  Bomb bombs_buff[max_bombs];
  slice(Bomb) bombs;
  // values are from Items enum
  Items board[total_board_cells];
  Items items[total_board_cells];
  u8 flames[total_board_cells];
  u16 steps_n;
} GameState;

typedef struct {
  u8 r;
  u8 g;
  u8 b;
  u8 a;
} RGBA;

#define RGB(r, g, b) (RGBA){r, g, b, 255}

u8 ItemToAsciiMap[] = {'.', '#', '+', 'o', '*', '?',
                       'a', 'r', 'k', '?', '0', '1'};

typedef enum : u8 {
  ActionStop = 0,
  ActionUp = 1,
  ActionDown = 2,
  ActionLeft = 3,
  ActionRight = 4,
  ActionBomb = 5,
} Action;

create_slice_type(Action);

RGBA ItemToColorMap[] = {
    [ItemPassage] = RGB(144, 224, 239),   // light blue
    [ItemRigid] = RGB(0, 180, 216),       // blue
    [ItemWood] = RGB(202, 240, 248),      // white
    [ItemBomb] = RGB(255, 188, 66),       // red
    [ItemFlames] = RGB(247, 146, 86),     // orange
    [5] = RGB(255, 166, 158),             // pink
    [ItemExtraBomb] = RGB(255, 188, 66),  // yellow
    [ItemIncrRange] = RGB(117, 221, 221), // green
    [ItemKick] = RGB(0, 150, 199),        // dark blue
    [9] = RGB(255, 166, 158),             // pink
    [ItemAgent0] = RGB(3, 4, 94),         // really dark blue
    [ItemAgent1] = RGB(143, 45, 86)       // really dark red,
};

RGBA BoolToColorMap[2] = {{}, RGB(255, 255, 255)};

void print_colored_ansi_cell(RGBA color) {
  printf("\033[48;2;%d;%d;%dm  \033[0m", color.r, color.g, color.b);
}

typedef struct {
  u64 x;
} Xorshift64State;

u64 xorshift64(Xorshift64State *rand_state) {
  u64 x = rand_state->x;
  x = x ^ (x << 13);
  x = x ^ (x >> 17);
  x = x ^ (x << 5);
  rand_state->x = x;
  return x;
}
