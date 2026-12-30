// The menu: a board in front of you. Hold X to open or close it, left stick to move around, tap X to choose.
#pragma once
void menu_init(void);
void menu_tick(void);
int  menu_open(void);
int  menu_pulled(void);                                      // the trigger was pulled for the board, and not let go since: nothing else may shoot
void notice_tick(void);                                      // the messages while you play, and the chat (notice.inc)
void notice_add(const char *s);
int  notice_wanted(const char *s);                           // not one of the small ones, which most people do not need
void chat_heard(int from, void *text);
void menu_forget(void);                                      // every group opens at its first page again
