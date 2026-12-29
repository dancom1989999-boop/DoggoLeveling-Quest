// The mod keeps itself up to date. See update.c
#pragma once
void update_tick(void);
int  update_on(void);
void update_switch(void);
const char *update_status(void);
int  update_newer(const char *a, const char *b);             // is version a newer than b
void update_sha(const unsigned char *d, unsigned n, char *hex);   // SHA-256, 64 letters and a zero
