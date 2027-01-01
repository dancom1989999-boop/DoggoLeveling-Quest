// Friends and clans over the internet, the same as Online.cs of the PC mod and with the same database. Nothing is sent before the player has switched it on.
// online.c thinks, on a thread of its own, one question after the other. onweb.c does the asking, with the web of the game, in its frames.
#pragma once
typedef struct { char uid[40], name[100], room[100], map[40]; int level, kills, awards, week, weekkills; double seen; } Mate;
#define BAND_NAMES 12
typedef struct { char tag[5], owner[40], chief[100]; int n, on, weekly, names; long long kills; struct { char name[100]; int level, on; } who[BAND_NAMES]; } Band;
typedef struct { char name[100], room[100], map[40]; int level, kills, awards, week, weekkills; } Self;      // room: "" = in no server
enum { MOST_FRIENDS = 60, MOST_WANTS = 20, MOST_MATES = 60, MOST_BANDS = 60 };
typedef struct {
    int known, trouble;                                      // the database has told how things are; the last try failed
    char uid[40], code[8], clan[5], asked[5], owner[40], problem[100];      // asked: the clan that I want to be let in. owner: who leads my clan
    int friend_n, want_n, join_n, mate_n, band_n;
    int all_n, all_on, others_week, all_week;                // of everyone in my clan. others_week: what the others killed in the week all_week
    long long all_kills, all_level;
    Mate friends[MOST_FRIENDS], wants[MOST_WANTS], joins[MOST_WANTS], mates[MOST_MATES];
    Band bands[MOST_BANDS];
} Online;
extern Online online;                                        // look at it between online_lock and online_free
void online_lock(void);
void online_free(void);
enum { ON_BEAT, ON_FULL, ON_ADD, ON_ACCEPT, ON_DECLINE, ON_BLOCK, ON_UNFRIEND, ON_MAKE, ON_ASK_IN, ON_ASK_NO_MORE, ON_LET_IN, ON_REFUSE, ON_KICK, ON_LEAD, ON_LEAVE, ON_CLANS, ON_DELETE, ON_HIDE };
#define CODE_LONG 6
int  online_real(const char *code);
int  online_fits(const char *tag);
void online_nice(const char *s, char *out, int size);        // a name that is safe to show and to send
double online_time(void);                                    // the clock of the server, milliseconds
int  online_is_on(const Mate *m);
// for onweb.c
void online_run(int what, const char *arg, const Self *me);  // one thing, to its end. Only on its own thread
void online_forget(void);
extern char online_sent[2400];                               // whom I asked, so that it can be taken back: with commas
extern int  online_gone;                                     // ON_DELETE has worked
// what online.c needs from it
int  web_ask(const char *what, const char *path, const char *body, char **text);       // 200 = good, 401 = not allowed, 0 = no connection. text: to be freed
void web_say(const char *text, int bad);
void web_keep(void);                                         // something changed that has to be in the file
double web_clock(void);                                      // mine, milliseconds since 1970
// for the menu
int  online_on(void);
int  online_place(void);                                     // my friends see where I am
void online_switch(void);
const char *online_letters(void);                           // the clan letters that I wore before I switched it on
void online_place_switch(void);
void online_do(int what, const char *arg);
void online_tick(void);
void online_fresh_clans(int now);
int  online_week(int *people);                               // titans of the others of my clan this week, -1 = there is no such clan
int  menu_at_friends(void);                                  // one of its pages is open
