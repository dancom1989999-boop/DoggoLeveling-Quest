// Part of menu.c, for the pages about the bosses: how much each stage of a fight takes, for the server you are in, on normal and on hard. The numbers are those of the bosses' own
// files: change them in both. The same as Healths.cs of the PC version.
static char hb[1400];
static int hn;
static void h_line(const char *what, const char *how, ...) { va_list v; hn += snprintf(hb + hn, sizeof hb - hn, "\n- %s: <b>", what); va_start(v, how); hn += vsnprintf(hb + hn, sizeof hb - hn, how, v); va_end(v); hn += snprintf(hb + hn, sizeof hb - hn, "</b>"); }
static const char *h_num(float f) { static char s[6][16]; static int k; k = (k + 1) % 6; snprintf(s[k], sizeof *s, "%s", num((int)(f + .5f))); return s[k]; }
static float h_crowd(void) { return .6f + .4f * (frost_slots() - 1); }      // hard: twice that
/// More with more places in the server, and twice as much on hard.
static void h_grows(const char *what, float all) { float h = all * h_crowd(); const char *a = h_num(h), *b = h_num(h * 2); h_line(what, "%s / %s", a, b); }
/// For the giants: so much alone and so much for each place more. That is hard, normal is half of it.
static void h_giant(const char *what, float one, float more) { float h = one + more * (frost_slots() - 1); const char *a = h_num(h * .5f), *b = h_num(h); h_line(what, "%s / %s", a, b); }
static int h_cuts(float v, int lo, int hi) { int i = (int)floorf(v + .5f); return i < lo ? lo : i > hi ? hi : i; }
static const char *health_of(int boss)
{
    int places = frost_slots();
    float c = h_crowd(), town = 20000.f + 10000.f * places;
    hn = snprintf(hb, sizeof hb, "<color=#FFC83D><b>Health, normal / hard</b></color>  for %d place%s\n", places, places == 1 ? "" : "s");
    switch (boss) {
    case 0: h_grows("1. Each of the 7 plates", 1500); h_grows("2. Its core", 10000); break;
    case 1: h_grows("1. Each of the 4 knots", 2000); h_grows("2. Its nape", 10000); break;
    case 2: h_grows("1. Each of the 4 rings", 1500); h_grows("2. The red jewel", 9000); break;
    case 3: h_grows("1. Each wing, tail, crest", 1500); h_grows("2. The storm stone", 9000); break;
    case 4: h_grows("1. Each of the 4 rings", 1500); h_grows("2. The purple stone", 9000); break;
    case 5: h_grows("1. Each of the 4 legs", 1500); h_grows("2. The red mark", 9000); break;
    case 6: h_grows("All of it, by barrels", 9000); break;
    case 7: h_grows("The stone on its back", 9000); break;
    case 8: h_line("No health", "the runes right 3 times"); break;
    case 9: h_grows("All of him", 9000); break;
    case 10: h_grows("All of it", 30000); break;
    case 11: h_grows("1. With the axe", 9000); h_grows("2. With the chainsaw", 9000); h_line("3. Burning", "3 / 4 trees"); break;
    case 12: h_line("1. Each soldier", "1,000"); h_grows("2. Captain Rusk", 9000); break;
    case 13: h_grows("1. At first", 7000); h_grows("2. Up again, at least", 1750); h_line("An arm or a leg", "one cut of 1,000, or 2,500 in all"); break;
    case 14:
        h_line("1. His legs", "%d / %d cuts", h_cuts(5 * c, 2, 20), h_cuts(5 * c * 1.4f, 2, 20)); h_line("2. Each leg", "3 hits of 1,100, then %d / %d cuts", h_cuts(4 + c, 5, 10), h_cuts(4 + c * 3, 5, 10)); h_line("His nape", "one hit of 1,100");
        h_line("3. Normal, his bare nape", "%s", h_num(5000 * c)); h_line("3. Hard, his legs each time", "%s", h_num(5000.f + 1500 * (in_room && people_n > 1 ? people_n - 1 : 0))); h_line("Hard, his back", "%s", h_num(24000 * c)); break;
    case 15: h_grows("1. Porco, until he falls", 2500); h_grows("1. Falco, until he falls", 2200); h_grows("2. His nape", 4000); break;
    case 16: h_giant("His nape", 20000, 20000); h_giant("His ankles, each time", 5000, 2500); break;
    case 17: h_giant("His nape", 20000, 20000); h_giant("His belly, each time", 4000, 2000); h_line("In Shiganshina, all of him", "%s", h_num(town)); h_line("1. Outside, by barrels", "%s", h_num(town * .25f)); h_line("2. Inside", "%s", h_num(town * .75f)); break;
    case 18: h_giant("Her nape", 20000, 20000); h_giant("Her ankles, each time", 5000, 2500); h_giant("The plate of bone", 1000, 1000); break;
    case 19: h_giant("His nape", 24000, 24000); h_giant("The ribs of one side", 4500, 2250); break;
    }
    return hb;
}
