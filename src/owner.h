// Is the one who wants to be admin really the maker of this mod? See owner.c
#pragma once
#include <stdint.h>
int owner_fresh(char *hex);                                  // 32 letters and a zero
int owner_signed(const char *text, const char *hex);
