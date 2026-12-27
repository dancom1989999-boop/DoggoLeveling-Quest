#pragma once
/// Puts mine in front of a method of the game. 1 if it worked; *old then calls the original.
int hook(void *klass, const char *name, int args, void *mine, void *old);
