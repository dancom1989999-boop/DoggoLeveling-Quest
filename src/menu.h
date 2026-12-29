// The menu: a board in front of you. Hold X to open or close it, left stick to move around, tap X to choose.
#pragma once
void menu_init(void);
void menu_tick(void);
int  menu_open(void);
int  menu_points(void);                                      // the hand points at the board: the trigger is for the menu
