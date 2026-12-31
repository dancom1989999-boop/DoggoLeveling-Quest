// The menu: a board in front of you. Hold X to open or close it, left stick to move around, tap X to choose.
#pragma once
void menu_init(void);
void menu_tick(void);
int  menu_open(void);
int  menu_pulled(void);                                      // the trigger was pulled for the board, and not let go since: nothing else may shoot
void notice_tick(void);                                      // the messages while you play, and the chat (notice.inc)
void notice_add(const char *s);
int  notice_rest(char *s);                                   // takes out what to do, if you do not want tips
int  notice_wanted(const char *s);                           // not one of the small ones, which most people do not need
void chat_heard(int from, void *text, int number);
void chat_hi(int from, int count, int tail);                 // so many he has written, and he can still send them from here on
void chat_asked(int from, int first);                        // he misses mine from this one on
int  chat_sent(void);
int  chat_tail(void);
void menu_forget(void);                                      // every group opens at its first page again
