// The mod keeps itself up to date. See update.c
#pragma once
void update_tick(void);
int  update_on(void);
void update_switch(void);
const char *update_status(void);
int  update_maps_on(void);                                   // did you want Doggo Maps
void update_look(void);                                      // look now
// the page Updates
int  update_window(void);                                    // 1 once: open the page, there is something new
int  update_asks(void);                                      // it waits for your answer
int  update_offered(int i);                                  // 0 the mod, 1 the maps
int  update_ticked(int i);
void update_flip(int i);
const char *update_new(int i);                               // which version
int  update_mb(int i);
const char *update_news(void);
void update_get(void);
void update_not_now(void);
const char *update_maps_status(void);
int  update_newer(const char *a, const char *b);             // is version a newer than b
void update_sha(const unsigned char *d, unsigned n, char *hex);   // SHA-256, 64 letters and a zero
