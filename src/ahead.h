// Loading ahead: ahead.inc, part of forest.c.
#pragma once
#include <stddef.h>
void ahead_file(const void *at, size_t n);                    // a file inside the mod: read once in the background while you play, so that it is there when it is needed
