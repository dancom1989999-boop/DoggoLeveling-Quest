// How long you need for each boss, and your best time. See records.c
#pragma once
void records_tick(void);
void records_won(const char *stat);
void records_died(void);
void records_spoil(void);                                    // the host took health from it
void records_heard(int yes);                                 // from the host: does this one count
int  records_shown(void);
void records_switch(void);
const char *records_line(int boss);                          // "alone 2:31.40   together 1:58.02", or nothing
extern const char *const boss_stats[];
