// The settings file that the loader's own menu shows: Mods, Configure Mods, DoggoLeveling.
#pragma once
void  config_start(void);
void  config_tick(void);
int   config_buttons(void);                                  // what opens the menu: 0 = X or both sticks, 1 = X, 2 = Y, 3 = both sticks
float config_loud(void);                                     // 0 to 1
int   config_flames(void);                                   // particles around blades
extern int config_open;                                      // 1 = someone switched OpenMenu on: open it
