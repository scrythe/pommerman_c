typedef struct {
  u8 row;
  u8 col;
} Position;

typedef union {
  Position position;
  u16 key;
} PositionUnion;

create_slice_type(Position);

typedef enum : u8 {
  ActionStop = 0,
  ActionUp = 1,
  ActionDown = 2,
  ActionLeft = 3,
  ActionRight = 4,
  ActionBomb = 5,
  ActionNoAction = 6, // for raylib (look at while loop)
} Action;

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
  Action moving_direction;
  u8 agent_owner;
} Bomb;

create_slice_type(Bomb);

#define board_size 11
#define total_board_cells (board_size * board_size)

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
  struct {
    Bomb ptr[max_bombs];
    u32 len;
  } bombs;
  // values are from Items enum
  Items board[total_board_cells];
  Items items[total_board_cells];
  u8 flames[total_board_cells];
  u16 steps_n;
} GameState;

u8 ItemToAsciiMap[] = {'.', '#', '+', 'o', '*', '?',
                       'a', 'r', 'k', '?', '0', '1'};

create_slice_type(Action);

Color ItemToColorMap[] = {
    [ItemPassage] = (Color){144, 224, 239, 255},  // light blue
    [ItemRigid] = (Color){0, 180, 216, 255},      // blue
    [ItemWood] = (Color){202, 240, 248, 255},     // white
    [ItemBomb] = (Color){0, 0, 0, 255},           // red
    [ItemFlames] = (Color){247, 146, 86, 255},    // orange
    [5] = (Color){255, 166, 158, 255},            // pink
    [ItemExtraBomb] = (Color){255, 188, 66, 255}, // yellow
    [ItemIncrRange] = (Color){0, 176, 80, 255},   // green
    [ItemKick] = (Color){0, 32, 96, 255},         // dark blue
    [9] = (Color){255, 166, 158, 255},            // pink
    [ItemAgent0] = (Color){102, 155, 188, 255},   // really dark blue
    [ItemAgent1] = (Color){143, 45, 86, 255}      // really dark red,
};

Color BoolToColorMap[2] = {{0, 0, 0, 255}, {255, 255, 255, 255}};

void print_colored_ansi_cell(Color color);

typedef struct {
  u64 x;
} Xorshift64State;

u64 xorshift64(Xorshift64State *rand_state);

void make_board(GameState *game_state, Xorshift64State *xorshift64_state);
void make_items(GameState *game_state, Xorshift64State *xorshift64_state);

void reset(GameState *game_state, Xorshift64State *xorshift64_state, u64 seed);
void step(GameState *game_state, Xorshift64State *xorshift64_state,
          Action agents_action[2]);
