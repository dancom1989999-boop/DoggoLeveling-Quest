// Another player can only change your levels after you said yes, until one of you leaves. The host can also bring you to them.
#pragma once
#include "il2.h"
void admin_tick(void);
void admin_allow(void);
void admin_deny(void);
void admin_stop(void);
int  admin_asking(void);
int  admin_active(void);
const char *admin_name(void);
int  admin_message(int from, int host, void **d, int n);
/// Gives or takes something from the shop by its name in the save ("own_blade_ice"), or a whole kind ("Blades"). How many it were.
int  item_give(const char *text, int yes, int kind);
