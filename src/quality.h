// The graphics levels of the Quest version, from Worse to The best. Good is how everything looked before there were levels.
#pragma once
#define QUALITIES 6
enum { Q_GOOD = 3 };
extern const char *const quality_names[QUALITIES], *const quality_texts[QUALITIES];
void quality_init(void);
int  quality(void);
void quality_set(int level);
void quality_level(void);                                    // a new level: the game's own graphics once more
int  quality_much(int n);                                    // so many pieces instead of n
int  quality_bits(void);                                     // so many pieces of dust at once
void  quality_sharp(int on);                                // while the menu is open
