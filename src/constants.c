typedef enum {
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

u8 ItemToAsciiMap[] = {'.', '#', '+', 'o', '*', '?',
                       'a', 'r', 'k', '?', '0', '1'};

typedef enum {
  ActionStop = 0,
  ActionUp = 1,
  ActionDown = 2,
  ActionLeft = 3,
  ActionRight = 4,
  ActionBomb = 5,
} Action;
