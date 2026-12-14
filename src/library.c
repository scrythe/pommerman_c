#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
// #include "raylib.h"
#include "../vendor/raylib/include/raylib.h"
#include <string.h>
#include <sys/random.h>
#include <time.h>
#include <x86intrin.h>

#define IS_MAIN
#include "base.c"
#include "profile.c"

#include "game.c"

#include "board.c"
#include "items.c"

#include "forward.c"
