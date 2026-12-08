#define _POSIX_C_SOURCE 200809L
// #include <math.h>
#include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
#include <time.h>
#include <x86intrin.h>

#define IS_MAIN
#include "base.c"
#include "profile.c"

int main() {
  profile_begin;
  profile_end;
  return 0;
}
