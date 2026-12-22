#include "visitors.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

struct Visitors {
    VisitorKind kind, called;
    long long start, next, cow_back;
    unsigned seed;
    bool met, mirror;         /* sides alternate from one visit to the next */
    int rockets;
    int done;                 /* finished tasks seen in the panel, or -1 */
    char root[256];
    bool stuck;
    ScenePixel *pixels;
    int capacity;
};

/* ---- Canvas ---------------------------------------------------------- */

typedef struct {
    ScenePixel *px;
    int w, h;
    bool front;               /* in front of the mountains */
    bool mirror;
    int shade;                /* percent of night over what does not glow */
    ColorRgb outline;         /* stands out from the current sky */
    const Scene *scene;
    const Digits *digits;
    const struct tm *now;
    unsigned seed;
} Canvas;

static int smaller(int a, int b) { return a < b ? a : b; }
static int larger(int a, int b) { return a > b ? a : b; }

static void put(Canvas *c, int x, int y, ColorRgb color, int alpha) {
    if (c->mirror) x = c->w - 1 - x;
    if (x < 0 || x >= c->w || y < 0 || y >= c->h || alpha <= 0) return;
    ScenePixel *p = &c->px[y * c->w + x];
    if (p->alpha && alpha < 100) color = mix(color, p->color, alpha);
    p->color = color;
    p->alpha = (uint8_t)larger(p->alpha, smaller(alpha, 100));
    p->front = c->front;
}

static const ColorRgb NIGHT_TINT = {24, 26, 58};

static ColorRgb shaded(const Canvas *c, ColorRgb color) {
    return mix(NIGHT_TINT, color, c->shade);
}

/* One letter per color. Uppercase and lowercase are related tones. */
static bool ink(const Canvas *c, char name, ColorRgb *out) {
    static const struct { char name; ColorRgb color; } inks[] = {
        {'k', {30, 30, 38}},    {'K', {82, 86, 100}},   {'g', {150, 156, 168}},
        {'w', {246, 246, 242}}, {'r', {216, 54, 50}},   {'o', {240, 138, 42}},
        {'y', {250, 208, 66}},  {'b', {146, 92, 56}},   {'d', {92, 56, 38}},
        {'B', {214, 152, 84}},  {'p', {242, 158, 168}}, {'s', {238, 190, 150}},
        {'n', {54, 98, 184}},   {'c', {134, 214, 238}}, {'e', {96, 184, 88}},
        {'E', {44, 118, 66}},   {'m', {134, 78, 176}}
    };
    if (name == '*') { *out = (ColorRgb){255, 238, 150}; return true; }
    if (name == '!') { *out = (ColorRgb){255, 64, 52}; return true; }
    if (name == 'S') { *out = c->outline; return true; }
    for (int i = 0; i < COUNT(inks); i++)
        if (inks[i].name == name) { *out = shaded(c, inks[i].color); return true; }
    return false;
}

typedef const char *const Art[];

static int art_width(const char *const *art) {
    int w = 0;
    for (; *art; art++) w = larger(w, (int)strlen(*art));
    return w;
}

static int art_height(const char *const *art) {
    int h = 0;
    while (art[h]) h++;
    return h;
}

/* (x, y) is the lower left corner. Quarter turns are clockwise. */
static void turned(Canvas *c, const char *const *art, int x, int y, bool flip, int turns) {
    int w = art_width(art), h = art_height(art);
    for (int r = 0; r < h; r++) {
        int len = (int)strlen(art[r]);
        for (int i = 0; i < len; i++) {
            ColorRgb color;
            if (!ink(c, art[r][i], &color)) continue;
            int dx = flip ? w - 1 - i : i, dy = h - 1 - r, tmp;
            switch (turns & 3) {
                case 1: tmp = dx; dx = dy; dy = w - 1 - tmp; break;
                case 2: dx = w - 1 - dx; dy = h - 1 - dy; break;
                case 3: tmp = dx; dx = h - 1 - dy; dy = tmp; break;
                default: break;
            }
            put(c, x + dx, y + dy, color, 100);
        }
    }
}

static void stamp(Canvas *c, const char *const *art, int x, int y) {
    turned(c, art, x, y, false, 0);
}

static void dot(Canvas *c, int x, int y, char name, int alpha) {
    ColorRgb color;
    if (ink(c, name, &color)) put(c, x, y, color, alpha);
}

static void box(Canvas *c, int x, int y, int w, int h, char name, int alpha) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) dot(c, x + i, y + j, name, alpha);
}

/* Three by five letters, one octal digit per row. 'a' is an accented A. */
static const char *letter(char ch) {
    static const char *const alphabet[] = {
        "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227",
        "11152", "55655", "44447", "57755", "65555", "75557", "65644", "25563", "65655",
        "34216", "72222", "55557", "55552", "55775", "55255", "55222", "71247"
    };
    switch (ch) {
        case '1': return "26227";
        case '2': return "61247";
        case '3': return "61216";
        case '?': return "61202";
        case '!': return "22202";
        case 'a': return "25755";
        default: return ch >= 'A' && ch <= 'Z' ? alphabet[ch - 'A'] : "00000";
    }
}

static int text_width(const char *s) { return 4 * (int)strlen(s) - 1; }

static void text(Canvas *c, const char *s, int x, int y, char name) {
    /* Words never read backwards, even when the scene does. */
    bool mirror = c->mirror;
    if (mirror) x = c->w - x - text_width(s);
    c->mirror = false;
    for (; *s; s++, x += 4) {
        const char *rows = letter(*s);
        for (int r = 0; r < 5; r++)
            for (int i = 0; i < 3; i++)
                if ((rows[r] - '0') >> (2 - i) & 1) dot(c, x + i, y + 4 - r, name, 100);
        if (*s == 'a') dot(c, x + 1, y + 6, name, 100);
    }
    c->mirror = mirror;
}

static void plate(Canvas *c, const char *s, int x, int y, char back, char front) {
    box(c, x, y, text_width(s) + 4, 7, back, 100);
    text(c, s, x + 2, y + 1, front);
}

static int bubble_width(const char *s) { return text_width(s) + 4; }

static void bubble(Canvas *c, const char *s, int x, int y) {
    int w = bubble_width(s);
    box(c, x + 1, y, w - 2, 7, 'w', 100);
    box(c, x, y + 1, w, 5, 'w', 100);
    text(c, s, x + 2, y + 1, 'k');
}

/* Behind whoever speaks, where the digits do not cover the words. */
static void say(Canvas *c, const char *s, int x, int y) {
    bubble(c, s, x - bubble_width(s) - 2, y);
    dot(c, x - 2, y + 3, 'w', 100);
}

/* ---- Movement -------------------------------------------------------- */

static int at(long long t, int speed) { return (int)(t * speed / 1000); }
static int frame(long long t, int ms, int count) { return (int)(t / ms % count); }
static int wave(long long t, int period, double size) {
    return (int)lround(size * sin(2 * 3.14159265358979323846 * (double)(t % period) / period));
}
static double between(long long t, long long from, long long to) {
    if (t <= from) return 0;
    if (t >= to) return 1;
    double f = (double)(t - from) / (double)(to - from);
    return f * f * (3 - 2 * f);
}
static int slide(int a, int b, double f) { return a + (int)lround((b - a) * f); }

static unsigned noise(unsigned x) {
    x = (x ^ x >> 16) * 0x45d9f3bu;
    x = (x ^ x >> 16) * 0x45d9f3bu;
    return x ^ x >> 16;
}

/* The free strip above the digits. Taller drawings reach down behind them. */
static int altitude(const Canvas *c, int tall) {
    int high = larger(0, c->h - tall), low = smaller(c->digits->top, high);
    return low + (int)(c->seed / 7 % (unsigned)(high - low + 1));
}

/* Highest point of the closest ridge under a walker. */
static int footing(const Canvas *c, int x, int w) {
    int top = 0;
    for (int i = 1; i < w - 1; i++) {
        int px = c->mirror ? c->w - 1 - x - i : x + i;
        if (px >= 0 && px < c->w) top = larger(top, scene_floor(c->scene, px));
    }
    return top;
}

/* ---- Drawings -------------------------------------------------------- */

static Art BIRD_UP = {"S...S", "SS.SS", "..S..", NULL};
static Art BIRD_DOWN = {"..S..", ".SSS.", "S...S", NULL};

static Art JET = {
    "..n................", "..nn...............", "..nnn..............",
    "..wwwwwwwwwwwww....", "wwwwnwnwnwnwnwwkk..", ".gwwwwwwwwwwwwwwww.",
    "......ggggg........", "....gggg...........", NULL
};

static Art PROP = {
    "rr.....cc....", "rrr...rccrr..", "rrrrrrrrrrrrk", ".rrrrwwwwwrrk",
    "...rrrrrrrrr.", ".......k.k...", NULL
};
static Art AIR_BALLOON = {
    "....rwr....", "..rrwwwrr..", ".yrrwwwrry.", "yyrrwwwrryy", "yyrrwwwrryy",
    "yyrrwwwrryy", ".yrrwwwrry.", "..rrwwwrr..", "...rwwwr...", "....www....",
    "....K.K....", "....K.K....", "....bbb....", "....bbb....", NULL
};
static Art BAT_UP = {"S.....S", "SS.S.SS", ".SSSSS.", "...S...", NULL};
static Art BAT_DOWN = {"...S...", ".SSSSS.", "SS.S.SS", "S.....S", NULL};
static Art PERCHED = {
    "....ggg..", "....gkgo.", "....gg...", "..kkkk...", ".kkkkkk..",
    "kkkkkkk..", "kkkkkk...", "k..g.g...", NULL
};
static Art SOAR_UP = {
    "k............k.", "kk..........kk.", ".kkk......kkk..", "...kkkkkkkkggo.",
    ".....kkkkk.....", NULL
};
static Art SOAR_DOWN = {
    ".....kkkkk.....", "...kkkkkkkkggo.", ".kkk......kkk..", "kk..........kk.", NULL
};
static Art SAUCER = {
    "......ccccc......", ".....cwccccc.....", "....ccccccccc....", "..ggggggggggggg..",
    "ggggggggggggggggg", "..KKKKKKKKKKKKK..", ".....KKKKKKK.....", NULL
};
static Art COW = {
    "..........k.k", "b.........www", "wwwwwwwwwwwkw", "wkkwwwkkwwwpp", "wkkwwwwkkww..",
    "wwwwwwwwwww..", ".w.w..pw.w...", ".k.k...k.k...", NULL
};
static Art COW_KICK = {
    "..........k.k", "b.........www", ".wwwwwwwwwwkw", "wkkwwwkkwwwpp", "wkkwwwwkkww..",
    "wwwwwwwwwww..", "w..w..p.w.w..", "k...k..k...k.", NULL
};
static Art CAPYBARA_A = {
    ".........dd...", "........bbbbbb", "........bbkbbb", ".bbbbbbbbbbbbd", "bbbbbbbbbbbbbd",
    "bbbbbbbbbbbb..", "bbbbbbbbbbb...", ".bbbbbbbbb....", "..d.d..d.d....", NULL
};
static Art CAPYBARA_B = {
    ".........dd...", "........bbbbbb", "........bbkbbb", ".bbbbbbbbbbbbd", "bbbbbbbbbbbbbd",
    "bbbbbbbbbbbb..", "bbbbbbbbbbb...", ".bbbbbbbbb....", ".d.d....d.d...", NULL
};
static Art CHICK = {".yy.", ".yko", "yyy.", NULL};
static Art BOY_A = {
    "..ddd.s", "..dss.r", "..sss.r", ".rrrrr.", "sr.rr..", "..rrr..", "..nnn..",
    ".nn.nn.", "nn...n.", "k....kk", NULL
};
static Art BOY_B = {
    "..ddd.s", "..dss.r", "..sss.r", ".rrrrr.", "s.rrr..", "..rrr..", "..nnn..",
    "..nnn..", "...nn..", "...kk..", NULL
};
static Art KITE_ART = {
    "....r....", "...rry...", "..rrryy..", ".rrrryyy.", "rrrrryyyy", ".nnnneee.",
    "..nnnee..", "...nne...", "....n....", NULL
};
static Art UMBRELLA_ART = {
    "......k......", "...rrwwwrr...", "..rrrwwwrrr..", ".rrrrwwwrrrr.", "rrrrrwwwrrrrr",
    "r..r..K..r..r", "......K......", "......K......", "......K.K....", "......KK.....", NULL
};
static Art CAT_WALK_A = {
    "o........o.o", "o........ooo", "oo.......kok", ".oooooooooop", "..oBooBoooo.",
    "..o.o...o.o.", "..w.w...w.w.", NULL
};
static Art CAT_WALK_B = {
    ".o.......o.o", "o........ooo", "oo.......kok", ".oooooooooop", "..oBooBoooo.",
    "...oo...oo..", "...ww...ww..", NULL
};
static Art CAT_SLEEP = {
    "........o.o.", "..oooo..ooo.", ".oBooBooooo.", "ooBooBokoko.", "oooooooopoo.", NULL
};
static Art HERO_ART = {
    ".........dd....", ".........ss....", "rrnnnnnnnnnnnss", "rrnnnnnnynnn...",
    "....rrr........", NULL
};
static Art CAPE_A = {"....rrrrr", "..rrrrrrr", "rrrrrrrr.", "rrr......", NULL};
static Art CAPE_B = {"r...rrrrr", "rrrrrrrrr", "..rrrrrr.", NULL};
static Art PIGEON_UP = {
    "...ww......", "...gww.....", "....gww.gg.", "ggggggggkgo", ".ggggggggg.",
    "...gggg....", NULL
};
static Art PIGEON_DOWN = {
    "........gg.", "ggggggggkgo", ".gggwwgggg.", "...gwwg....", "...ww......", NULL
};
static Art ENVELOPE = {
    "wwwwwwwwwwwwwww", "wKwwwwwwwwwwwKw", "wwKKwwwwwwwKKww", "wwwwKKwwwKKwwww",
    "wwwwwwKrKwwwwww", "wwwwwwwwwwwwwww", "wwwwwwwwwwwwwww", "wwwwwwwwwwwwwww", NULL
};
static Art TOUCAN_UP = {
    ".....SS...........", ".....SSS..kkkoooo.", "kkk..SSSkkkcokoooo", "..kkkkkkkkwwoooook",
    "....kkkkkkkww.....", "......rr..........", NULL
};
static Art TOUCAN_DOWN = {
    "..........kkkoooo.", "kkk..kkkkkkcokoooo", "..kkSSSkkkwwoooook", "....SSSkkkkww.....",
    "....SS.rr.........", NULL
};
static Art SACI_ART = {
    "...rrr...", "..rrrrr..", "..dkdk..b", "..dwwbbbb", ".ddddddd.", ".d.ddd.d.",
    "...rrr...", "....d....", "....d....", "....dd...", NULL
};
static Art MOTORBIKE = {
    "......rrr.......", "yyyy..rcc.......", "yyyy..rrr.......", "yyyynnnnsss.....",
    "yyyynnnn...K....", "rrrrnnnnrrrrK...", "..rrrrrrrrrrr...", ".KKK.ggggg.KKK..",
    "KgggK.....KgggK.", "KgggK.....KgggK.", ".KKK.......KKK..", NULL
};
static Art DOG_A = {
    "B........B.B..", ".B.......BBB..", ".BB......BkBBk", "..BBBBBBBBBBp.", "..BBBBBBBBB...",
    "..BBBBBBBB....", ".B.B....B.B...", "B...B..B...B..", NULL
};
static Art DOG_B = {
    ".........B.B..", "BB.......BBB..", ".BB......BkBBk", "..BBBBBBBBBBp.", "..BBBBBBBBB...",
    "..BBBBBBBB....", "...BB..BB.....", "...B.BB.B.....", NULL
};
static Art PAPER_BALLOON = {
    "...rrr...", "..ryyyr..", ".rryyyrr.", "nnnyyynnn", "eenwwwnee", ".eewwwee.",
    "..e***e..", "...***...", NULL
};
static Art WITCH_ART = {
    ".....m...........", ".....mm..........", "....mmmm.........", "..mmmmmmmm.......",
    "...ooeke.........", "..ooeeeee........", "..mmmmm..........", ".mmmmmmmee.......",
    "yy.mmmmmm........", "yyybbbbbbbbbbbbbb", "yy...kk..........", NULL
};
static Art SLEIGH = {
    ".......rrr.....", "......rrrrw....", "..bb..sksk.....", ".bbbb.wwww.....",
    ".bbbb.rwwrr....", "r.bbbrrrrrrss..", "rrrrrrrrrrrr..r", "ryrryrryrryrrrr",
    ".rrrrrrrrrrrrr.", "..y...y...y..y.", "yyyyyyyyyyyyyy.", NULL
};
static Art REINDEER_A = {
    ".......B.B.", "........BB.", ".......bkb.", "b......bbbk", ".bbbbbbbb..",
    ".bbbbbbb...", ".b.b..b.b..", "b.b....b.b.", NULL
};
static Art REINDEER_B = {
    ".......B.B.", "........BB.", ".......bkb.", "b......bbbk", ".bbbbbbbb..",
    ".bbbbbbb...", "..bb..bb...", "..bb..bb...", NULL
};
static Art ALIEN_ART = {
    ".eeeee.", "eeeeeee", "ekkekke", "ekkekke", ".eeeee.", "..eke..", "...e...",
    "..eee..", NULL
};
static Art DRAGON_UP = {
    "...EEE.........", "...EEEE...e.e..", "....EEEE..eeee.", "e....EEE.eekeoo",
    "ee..eeeeeeeeeoo", ".eeeeeeeeeee...", "....yyyyyy.....", ".....e...e.....", NULL
};
static Art DRAGON_DOWN = {
    "..........e.e..", "..........eeee.", "e........eekeoo", "ee..eeeeeeeeeoo",
    ".eeeEEEEeeee...", "....EEEEyy.....", "...EEEE..e.....", "...EE..........", NULL
};
static Art ASTRONAUT_A = {
    "..wwwww..", ".wwwwwww.", ".wnnnnww.", ".wnncnww.", ".wnnnnww.", "..wwwww..",
    ".wwwwwww.", "w.wrwnw.w", "w.wwwww.w", "..ww.ww..", "..ww.ww..", "..gg.gg..", NULL
};
static Art ASTRONAUT_B = {
    "..wwwww.w", ".wwwwwwww", ".wnnnnwww", ".wnncnww.", ".wnnnnww.", "..wwwww..",
    ".wwwwwww.", "w.wrwnw..", "w.wwwww..", "..ww.ww..", "..ww.ww..", "..gg.gg..", NULL
};
/* Falcon 9: the wide fairing, the second stage, then the reusable booster. */
static Art FALCON_TOP = {
    "...w...", "..wwg..", ".wwwwg.", "wwwwwwg", "wwwwwwg", "wwwwwwg", ".wwwwg.",
    ".wwwwg.", ".wwwwg.", NULL
};
static Art FALCON_BOOSTER = {
    ".kkkkk.", ".kkkkk.", "KwwwwgK", ".wwwwg.", ".wnnwg.", ".wwwwg.", ".wwwwg.",
    ".wwwwg.", ".wwwwg.", ".wwwwg.", ".wwwwg.", ".wwwwg.", ".wwwwg.", "kwwwwgk",
    "kwwwwgk", ".kKkKk.", NULL
};
static Art TURTLE_A = {
    "...EeEeE.....", "..eEeEeEe..ee", ".EeEeEeEeE.ek", "eEeEeEeEeEeee", ".BBBBBBBBB...",
    "..ee....ee...", NULL
};
static Art TURTLE_B = {
    "...EeEeE.....", "..eEeEeEe..ee", ".EeEeEeEeE.ek", "eEeEeEeEeEeee", ".BBBBBBBBB...",
    ".ee....ee....", NULL
};
static Art OWL_ART = {
    "b.......b", "bbbbbbbbb", "kkkkbkkkk", "kywkkkywk", "kwwkykwwk", "kkkkykkkk",
    "bbBBBBBbb", "bbBdBdBbb", "bbBBBBBbb", ".bbBBBbb.", "..o...o..", NULL
};
static Art OWL_BLINK = {
    "b.......b", "bbbbbbbbb", "kkkkbkkkk", "kBBkkkBBk", "kkkkykkkk", "kkkkykkkk",
    "bbBBBBBbb", "bbBdBdBbb", "bbBBBBBbb", ".bbBBBbb.", "..o...o..", NULL
};

/* ---- Scripts. Each returns false once it is over. -------------------- */

static void formation(Canvas *c, long long t, int x, int y, int missing) {
    static const int seats[][2] = {{0, 0}, {-8, 2}, {-8, -3}, {-16, 4}, {-16, -6}};
    for (int i = 0; i < COUNT(seats); i++)
        if (i != missing)
            stamp(c, frame(t + i * 90, 260, 2) ? BIRD_UP : BIRD_DOWN, x + seats[i][0], y + seats[i][1]);
}

static bool flock(Canvas *c, long long t) {
    int x = at(t, 13) - 6, y = c->h - 8;
    formation(c, t, x, y, -1);
    /* The one who overslept. */
    int late = x - 46 + wave(t, 2600, 3), low = y - 2 + wave(t, 900, 2);
    stamp(c, frame(t, 100, 2) ? BIRD_UP : BIRD_DOWN, late, low);
    if (frame(t, 400, 2)) {
        dot(c, late - 2, low + 4, 'c', 100);
        dot(c, late - 4, low + 2, 'c', 100);
    }
    return late < c->w;
}

static bool plane(Canvas *c, long long t) {
    int x = at(t, 20) - 19, y = altitude(c, 8);
    for (int i = 0; i < 80; i++) {
        /* The trail widens and breaks up as it gets older. */
        if (i > 30 && noise((unsigned)(x - i)) % 50 < (unsigned)(i - 30)) continue;
        dot(c, x - i, y + 3, 'w', 80 - i);
        if (i > 25) dot(c, x - i, y + 4, 'w', 50 - i / 2);
    }
    stamp(c, JET, x, y);
    if (frame(t, 500, 2)) dot(c, x, y + 5, '!', 100);
    return x - 80 < c->w;
}

static bool balloon(Canvas *c, long long t) {
    int x = at(t, 5) - 11, y = altitude(c, 15) + wave(t, 9000, 1);
    stamp(c, AIR_BALLOON, x, y);
    if (t / 1000 % 6 < 2) {
        dot(c, x + 5, y + 3 + frame(t, 120, 2), '*', 100);
        dot(c, x + 5, y + 2, '!', 100);
    }
    return x < c->w;
}

static bool bats(Canvas *c, long long t) {
    bool any = false;
    for (int i = 0; i < 6; i++) {
        long long own = t - i * 700;
        int x = at(own, 24) + wave(own, 1700 + i * 130, 6) - 8;
        int y = c->h * 6 / 10 + wave(own, 1100 + i * 210, 4) + i % 3 * 4;
        if (own > 0) stamp(c, frame(own, 110, 2) ? BAT_UP : BAT_DOWN, x, y);
        any |= x < c->w;
    }
    return any;
}

static bool fireflies(Canvas *c, long long t) {
    int side = larger(16, c->scene->side);
    for (int i = 0; i < 22; i++) {
        unsigned own = noise(c->seed + (unsigned)i);
        int x = (int)(own % (unsigned)side) + wave(t + own % 5000, 5200 + (int)(own % 2000), 4);
        int y = 3 + (int)(own / 97 % 20) + wave(t + own % 3000, 3900 + (int)(own % 1500), 3);
        if (i & 1) x = c->w - 1 - x;
        double glow = sin((double)(t + own % 4000) / 520.0 + i) * between(t, 0, 2000) *
                      (1 - between(t, 22000, 25000));
        if (glow <= 0.1) continue;
        int alpha = (int)(100 * glow);
        for (int k = -1; k <= 1; k += 2) {
            dot(c, x + k, y, '*', alpha / 4);
            dot(c, x, y + k, '*', alpha / 4);
        }
        dot(c, x, y, '*', alpha);
    }
    return t < 25000;
}

static bool banner(Canvas *c, long long t) {
    static const char *const words[] = {"BEBA aGUA", "Ja SALVOU?", "SEXTOU!"};
    const char *s = words[c->now->tm_wday == 5 ? 2 : c->seed / 11 % 2];
    int w = text_width(s) + 6, x = at(t, 13) - 13, y = altitude(c, 8);
    stamp(c, PROP, x, y + 1);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 2 : 5), 'K', 100);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 3 : 4), 'K', 100);
    for (int i = 1; i < 6; i++) dot(c, x - i, y + 4, 'K', 100);
    int left = x - 5 - w;
    box(c, left, y, w, 8, 'w', 100);
    text(c, s, left + 3, y + 1, 'r');
    /* A tail that flaps. */
    for (int j = 0; j < 8; j++)
        for (int i = 1; i <= 4; i++)
            if (abs(2 * j - 7) / 2 >= i - frame(t, 200, 2)) dot(c, left - i, y + j, 'r', 100);
    return left - 5 < c->w;
}

static bool vulture(Canvas *c, long long t) {
    /* The second digit makes a good perch. */
    int px = c->digits->x + c->digits->step + 2 * c->digits->scale, py = c->digits->top;
    if (t < 5000) {
        double f = between(t, 0, 5000);
        stamp(c, f > 0.75 || frame(t, 380, 3) ? SOAR_UP : SOAR_DOWN,
              slide(-16, px - 2, (double)t / 5000), slide(larger(py + 4, c->h - 7), py + 1, f));
        return true;
    }
    if (t < 15000) {
        bool back = (t > 7000 && t < 9000) || (t > 11000 && t < 12200);
        turned(c, PERCHED, px, py, back, 0);
        return true;
    }
    double f = (double)(t - 15000) / 5000;
    stamp(c, frame(t, 260, 2) ? SOAR_UP : SOAR_DOWN, slide(px, c->w + 2, f), slide(py + 1, c->h - 5, f));
    return f < 1;
}

static void saucer(Canvas *c, long long t, int x, int y) {
    stamp(c, SAUCER, x, y);
    for (int i = 0; i < 5; i++)
        dot(c, x + 2 + i * 3, y + 2, (i + t / 200) % 3 ? '*' : '!', 100);
}

static void beam(Canvas *c, int x, int top, int bottom, int strength) {
    for (int y = bottom; y < top; y++) {
        int half = 3 + (top - y) / 4;
        for (int i = -half; i <= half; i++) dot(c, x + i, y, '*', strength * (12 - abs(i)) / 12);
    }
}

/* She is taken from behind the mountains and left in front of them. */
static bool abduction(Canvas *c, long long t, bool back) {
    int middle = larger(12, smaller(c->scene->side / 2, 34)), hover = c->h - 11;
    int ground = back ? footing(c, middle - 6, 13) + 1 : 5;
    double come = between(t, 0, 3000), leave = between(t, 12500, 14000);
    int x = slide(-20, middle, come) + slide(0, c->w + 20, leave) + wave(t, 1600, 1);
    int y = slide(c->h, hover, come) + slide(0, 8, leave);
    c->front = back;
    if (t > 3300 && t < 12000) {
        beam(c, middle, hover, back ? ground : 0, 45);
        double f = between(t, 4200, 11000);
        if (back) f = 1 - f;
        int cow = slide(ground, hover - 3, f);
        if (f < 1 || back) stamp(c, frame(t, 220, 2) ? COW : COW_KICK, middle - 6 + wave(t, 1500, 1), cow);
    } else if (back ? t >= 12000 : t <= 3300) {
        stamp(c, COW, middle - 6, ground);
    }
    c->front = true;
    saucer(c, t, x - 8, y);
    if (!back && t > 5200 && t < 9000) bubble(c, "MU?!", middle + 11, smaller(c->digits->top, c->h - 7));
    if (back && t > 14300) {
        /* She walks away as if nothing had happened. */
        bubble(c, t < 16600 ? "MU" : "OI", middle + 9, larger(ground + 9, c->digits->top - 24));
    }
    return t < (back ? 19000 : 14200);
}

static bool capybara(Canvas *c, long long t) {
    /* A long stop halfway, just because. */
    long long half = (c->w / 2 + 7) * 1000LL / 6, stop = 6000;
    bool resting = t > half && t < half + stop;
    long long walked = t < half ? t : resting ? half : t - stop;
    int x = at(walked, 6) - 14, y = footing(c, x, 14);
    stamp(c, !resting && frame(t, 420, 2) ? CAPYBARA_B : CAPYBARA_A, x, y);
    stamp(c, CHICK, x + 3, y + 8 + (resting && frame(t, 300, 4) == 0));
    return x < c->w;
}

static bool kite(Canvas *c, long long t) {
    int x = at(t, 15) - 10, y = footing(c, x, 7);
    stamp(c, frame(t, 150, 2) ? BOY_A : BOY_B, x, y);
    int kx = x + 22 + wave(t, 2300, 3), ky = c->h - 11 + wave(t, 1700, 2);
    stamp(c, KITE_ART, kx, ky);
    for (int i = 0; i < 12; i++) {
        int tx = kx + 4 - i, ty = ky - 1 - i / 2 + wave(t + i * 130, 900, 1);
        dot(c, tx, ty, i % 4 == 3 ? 'r' : 'w', 100);
    }
    if (frame(t, 1000, 4) == 3) say(c, "VOLTA!", x, y);
    return x - 28 < c->w;
}

static bool umbrella(Canvas *c, long long t) {
    int x = at(t, 17) - 13 + wave(t, 3100, 5), y = altitude(c, 13) - 2 + wave(t, 2100, 3);
    turned(c, UMBRELLA_ART, x, larger(0, y), false, frame(t, 650, 4));
    return x < c->w + 6;
}

static bool cat(Canvas *c, long long t) {
    const Digits *d = c->digits;
    /* From behind the third digit to the upper dot of the first colon. */
    int colon = d->x + 2 * d->step + 3 * d->scale - 6, dot_top = d->top - 2 * d->scale;
    int perch = d->x + 3 * d->step;
    if (t < 2000) {
        turned(c, CAT_WALK_A, perch, slide(d->top - 9, d->top, between(t, 0, 1600)), true, 0);
    } else if (t < 3600 || (t >= 27000 && t < 28600)) {
        double f = between(t, 2400, 3500);
        if (t >= 27000) f = 1 - between(t, 27400, 28500);
        int hop = (int)lround(5 * f * (1 - f));
        turned(c, CAT_WALK_B, slide(perch, colon, f), slide(d->top, dot_top, f) + hop, t < 27000, 0);
    } else if (t < 27000) {
        stamp(c, CAT_SLEEP, colon, dot_top);
        long long nap = t % 2400;
        if (t > 5000 && nap > 500) text(c, "Z", colon + 13, dot_top + 4 + (int)(nap / 800), 'w');
        if (t > 5000 && nap > 1400) dot(c, colon + 18, dot_top + 10, 'w', 100);
    } else {
        stamp(c, CAT_WALK_A, perch, slide(d->top, d->top - 9, between(t, 28900, 30200)));
    }
    return t < 30200;
}

static bool hero(Canvas *c, long long t) {
    int y = altitude(c, 7), stop = c->w * 3 / 5;
    long long out = (stop + 16) * 1000LL / 42, pause = 2200, back = out + pause + out, again = back + 1500;
    if (t < out + pause) {
        int x = smaller(stop, at(t, 42) - 16);
        stamp(c, HERO_ART, x, y + (t > out ? wave(t, 900, 1) : 0));
        if (t > out + 400) say(c, "CAPA!", x, y - 1);
    } else if (t < back) {
        turned(c, HERO_ART, stop - at(t - out - pause, 42), y, true, 0);
    } else if (t > again) {
        int x = at(t - again, 42) - 16;
        stamp(c, HERO_ART, x, y);
        stamp(c, frame(t, 130, 2) ? CAPE_A : CAPE_B, x + 1, y + 3);
        return x < c->w;
    }
    return true;
}

static bool pigeon(Canvas *c, long long t) {
    /* Sinks little by little, then flaps its way up again. */
    long long cycle = t % 2600;
    int sag = cycle < 1700 ? (int)(cycle / 340) : (int)((2600 - cycle) / 180);
    int x = at(t, 9) - 15, y = larger(0, altitude(c, 17) - sag);
    stamp(c, ENVELOPE, x, y);
    dot(c, x + 5, y + 8, 'K', 100);
    dot(c, x + 9, y + 8, 'K', 100);
    stamp(c, frame(t, cycle < 1700 ? 200 : 90, 2) ? PIGEON_UP : PIGEON_DOWN, x + 2, y + 9);
    if (cycle > 1700) dot(c, x, y + 13, 'c', 100);
    return x < c->w;
}

static bool toucan(Canvas *c, long long t) {
    int x = at(t, 15) - 18, y = altitude(c, 7) + wave(t, 1500, 1);
    stamp(c, frame(t, 230, 2) ? TOUCAN_UP : TOUCAN_DOWN, x, y);
    return x < c->w;
}

static bool saci(Canvas *c, long long t) {
    int x = at(t, 13) - 16, y = footing(c, x, 13);
    int up = y + 1 + abs(wave(t, 900, 1));
    stamp(c, SACI_ART, x + 2, up);
    for (int j = 0; j < 12; j++) {
        int half = 2 + j * 6 / 11, sway = wave(t + j * 70, 800, 1);
        for (int i = -half; i <= half; i++) {
            int phase = (int)((i + j * 3 + t / 45) % 7 + 7) % 7;
            if (phase < 3) dot(c, x + 6 + i + sway, y + j, phase ? 'w' : 'B', 55);
        }
    }
    for (int i = 0; i < 5; i++) {
        unsigned leaf = noise((unsigned)i + 40u);
        dot(c, x + 6 + wave(t + leaf % 900, 900, 11), y + 2 + i * 3, i & 1 ? 'e' : 'B', 100);
    }
    return x < c->w + 6;
}

static bool caramelo(Canvas *c, long long t) {
    int x = at(t, 24) - 16, y = footing(c, x, 15);
    stamp(c, MOTORBIKE, x, y + frame(t, 170, 2) % 2);
    for (int i = 0; i < 3; i++)
        dot(c, x - 2 - i * 2 - frame(t, 90, 2), y + 1 + i, 'g', 70 - i * 20);
    int dog = x - 30 + wave(t, 2400, 4), dy = footing(c, dog, 14);
    stamp(c, frame(t, 130, 2) ? DOG_A : DOG_B, dog, dy + frame(t, 130, 2));
    if (t / 700 % 3 == 1) say(c, "AU!", dog, dy);
    return dog < c->w;
}

static bool junina(Canvas *c, long long t) {
    bool any = false;
    for (int i = 0; i < 3; i++) {
        long long own = t - i * 2600;
        int x = larger(18, c->scene->side) * (8 + i * 26) / 100 + at(own, 1) + wave(own, 5200, 2);
        int y = at(own, 4) - 6;
        if (own < 0) { any = true; continue; }
        c->front = false;
        stamp(c, PAPER_BALLOON, x, y);
        dot(c, x + 4, y - 1 + frame(own, 140, 2), '!', 100);
        any |= y < c->h;
    }
    return any;
}

static bool witch(Canvas *c, long long t) {
    const Scene *s = c->scene;
    bool moon = !s->sun && s->disk;
    int x = at(t, 17) - 17, y = moon ? s->y - 4 : altitude(c, 11);
    y = larger(0, smaller(y + wave(t, 2300, 1), c->h - 12));
    stamp(c, WITCH_ART, x, y);
    for (int i = 0; i < 14; i++)
        if (noise((unsigned)(x - i * 2)) % 3 == 0)
            dot(c, x - 2 - i * 2, y + 1 + (int)(noise((unsigned)i + (unsigned)(t / 200)) % 3), '*', 90 - i * 6);
    return x - 30 < c->w;
}

static bool santa(Canvas *c, long long t) {
    int x = at(t, 15) - 62, y = altitude(c, 12);
    for (int i = 0; i < 24; i++) {
        unsigned own = noise((unsigned)i + (unsigned)(t / 260) * 31u);
        dot(c, x - (int)(own % 34), y + (int)(own / 40 % 7), i % 3 ? '*' : 'w', 90 - (int)(own % 34) * 2);
    }
    stamp(c, SLEIGH, x, y + wave(t, 1500, 1));
    for (int i = 0; i < 3; i++) {
        int rx = x + 20 + i * 14, ry = y + 2 + i + wave(t + 300 + i * 200, 1500, 1);
        for (int k = 0; k < 7; k++) dot(c, rx - 5 + k, ry + 3, 'B', 100);
        stamp(c, frame(t + i * 130, 260, 2) ? REINDEER_A : REINDEER_B, rx, ry);
        /* Rudolph leads. */
        if (i == 2) {
            dot(c, rx + 10, ry + 4, '!', 100);
            dot(c, rx + 11, ry + 4, '!', 35);
            dot(c, rx + 10, ry + 5, '!', 35);
        }
    }
    if (t / 1000 % 5 < 2) say(c, "HO HO HO", x, smaller(y + 4, c->h - 7));
    return x - 36 < c->w;
}

static bool alien(Canvas *c, long long t) {
    int x = at(t, 10) - 18, y = altitude(c, 14) + wave(t, 2600, 1);
    stamp(c, ALIEN_ART, x + 5, y + 5);
    bool up = frame(t, 280, 2);
    dot(c, x + 11, y + 6, 'e', 100);
    dot(c, x + 12, y + 7, 'e', 100);
    dot(c, x + (up ? 13 : 14), y + (up ? 9 : 8), 'e', 100);
    dot(c, x + (up ? 13 : 13), y + 8, 'e', 100);
    for (int r = 3; r < 7; r++) {
        const char *row = SAUCER[r];
        for (int i = 0; row[i]; i++) if (row[i] != '.') dot(c, x + i, y + 6 - r, row[i], 100);
    }
    for (int i = 0; i < 5; i++) dot(c, x + 2 + i * 3, y + 2, (i + t / 200) % 3 ? '*' : '!', 100);
    if (t / 1000 % 6 > 3) say(c, "OI!", x + 2, c->h - 8);
    return x < c->w;
}

static bool dragon(Canvas *c, long long t) {
    int x = at(t, 13) - 6, y = c->h - 8;
    formation(c, t, x, y, 2);
    int dx = x - 34, dy = larger(1, y - 1);
    stamp(c, frame(t, 260, 2) ? DRAGON_UP : DRAGON_DOWN, dx, dy + (frame(t, 260, 2) ? 0 : -1));
    /* The beak is only held by a string, and the hiccups do not help. */
    long long hiccup = t % 5200;
    if (hiccup > 3600 && hiccup < 4500) {
        int reach = (int)(hiccup - 3600) / 90;
        for (int i = 0; i < reach; i++)
            for (int j = -i / 3; j <= i / 3; j++)
                dot(c, dx + 15 + i, dy + 3 + j, (i + j + reach) % 3 ? '*' : '!', 100 - i * 5);
    }
    return dx < c->w;
}

static bool astronaut(Canvas *c, long long t) {
    int x = at(t, 6) - 12, y = altitude(c, 13) + wave(t, 11000, 2);
    turned(c, frame(t, 350, 2) ? ASTRONAUT_A : ASTRONAUT_B, x, larger(0, y), false, frame(t, 5200, 4));
    /* The hose that should have been attached to something. */
    for (int i = 0; i < 16; i++) dot(c, x - i, y + 4 + wave(t + i * 260, 3600, 2), 'g', 90 - i * 3);
    return x - 16 < c->w;
}

static void smoke(Canvas *c, int x, int y, int spread, int alpha, long long t) {
    for (int i = -spread; i <= spread; i++) {
        int tall = 2 + (spread - abs(i)) / 4 + (int)(noise((unsigned)(i + 500) + (unsigned)(t / 160)) % 3);
        for (int j = 0; j < tall; j++) dot(c, x + i, y + j, (i + j) % 3 ? 'w' : 'g', alpha - j * 6);
    }
}

static void plume(Canvas *c, int x, int y, int length, int ground, long long t) {
    for (int j = 0; j < length && y - 1 - j >= ground; j++) {
        int half = j < 2 ? 1 : j < length * 2 / 3 ? 2 : 1;
        if (j > length - 3 && noise((unsigned)(j + t / 50)) % 2) continue;
        for (int i = -half; i <= half; i++)
            dot(c, x + i, y - 1 - j, abs(i) == half || j > length / 2 ? 'o' : '*', 100 - j * 40 / length);
    }
}

/* A launch, and the booster coming home on the other side. */
static bool rocket(Canvas *c, long long t) {
    int side = c->scene->side, pad = larger(8, side * 2 / 5);
    int base = footing(c, pad - 5, 11), landing = c->w - 1 - pad;
    int height = art_height(FALCON_TOP) + art_height(FALCON_BOOSTER);
    const long long ignition = 3000, liftoff = 4000, gone = 9000, home = 15000;
    double up = t <= liftoff ? 0 : (double)(t - liftoff) / (double)(gone - liftoff);
    int y = base + 1 + (int)(up * up * (c->h + 26));

    if (t < gone + 2500) {
        plate(c, "SPACEX", pad + 9, 0, 'k', 'w');
        if (t < gone) for (int i = -5; i <= 5; i++) dot(c, pad + i, base, 'K', 100);
    }
    if (t < ignition) {
        static const char *const count[] = {"3", "2", "1"};
        plate(c, count[t / 1000], pad + 5, base + height - 6, 'r', 'w');
        /* Vapor from the tanks. */
        for (int i = 0; i < 4; i++) dot(c, pad + 3 + i + frame(t, 200, 2), base + 16 - i, 'w', 70 - i * 15);
    }
    if (t < gone) {
        if (t < liftoff) {
            /* The tower lets go when the engines light up. */
            int lean = t > ignition ? 2 : 0;
            for (int j = 0; j < 20; j++) dot(c, pad - 5 - lean * j / 21, base + j, j % 3 ? 'K' : 'g', 100);
        }
        int shake = t > ignition && t < liftoff ? frame(t, 60, 2) : 0;
        stamp(c, FALCON_BOOSTER, pad - 3 + shake, y);
        stamp(c, FALCON_TOP, pad - 3 + shake, y + art_height(FALCON_BOOSTER));
        if (t > ignition) plume(c, pad + shake, y, t < liftoff ? 3 : 12, base, t);
    }
    if (t > ignition && t < gone + 2500) {
        int spread = 4 + (int)((t - ignition) / 230);
        smoke(c, pad, base, smaller(spread, 17), t < 7500 ? 90 : (int)(90 * (gone + 2500 - t) / (gone - 5000)), t);
    }

    if (t > gone + 1500) {
        int ground = footing(c, landing - 6, 13);
        double f = (double)(t - gone - 1500) / (double)(home - gone - 1500);
        double left = f >= 1 ? 0 : (1 - f) * (1 - f);
        int by = ground + 3 + (int)(left * (c->h + 8));
        for (int i = -7; i <= 7; i++) dot(c, landing + i, ground, i % 2 ? 'y' : 'K', 100);
        stamp(c, FALCON_BOOSTER, landing - 3, by);
        if (f > 0.55)
            for (int i = 0; i < 3; i++) {
                dot(c, landing - 3 - i, by + 1 - i, 'g', 100);
                dot(c, landing + 3 + i, by + 1 - i, 'g', 100);
            }
        if (f > 0.15 && f < 1) plume(c, landing, by, 4 + frame(t, 70, 3), ground, t);
        if (f > 0.85 && t < home + 2000)
            smoke(c, landing, ground, 9, t < home ? 70 : (int)(70 * (home + 2000 - t) / 2000), t);
        if (t > home + 500) {
            const char *s = "TAREFA FEITA!";
            plate(c, s, landing - 12 - text_width(s), 0, 'E', 'w');
            /* A little party over the pad. */
            for (int i = 0; i < 26; i++) {
                unsigned own = noise((unsigned)i + c->seed);
                int fall = (int)((t - home - 500) / (70 + own % 40));
                int cx = landing - 14 + (int)(own / 41 % 29);
                if (fall < 30) dot(c, cx, c->h - 2 - fall - (int)(own % 9), "ryenmo"[i % 6], 100);
            }
        }
    }
    return t < home + 5500;
}

static bool turtle(Canvas *c, long long t) {
    /* As slow as the task it stands for, but it gets there. */
    int x = at(t, 4) - 13, y = footing(c, x, 13);
    stamp(c, frame(t, 700, 2) ? TURTLE_A : TURTLE_B, x, y);
    if (t / 1000 % 14 > 10) say(c, "CALMA!", x, y);
    return x < c->w;
}

static bool owl(Canvas *c, long long t) {
    double show = between(t, 0, 1200) * (1 - between(t, 16000, 17200));
    int x = 4, y = slide(-12, footing(c, x, 9), show);
    stamp(c, t % 3400 < 220 ? OWL_BLINK : OWL_ART, x, y);
    if (t > 1700 && t < 15800) {
        int lift = t < 9000 ? 0 : abs(wave(t, 700, 1));
        box(c, x + 9, y + 2, 2, 1, 'o', 100);
        plate(c, "VAI DORMIR", x + 11, lift, 'w', 'r');
    }
    return t < 17200;
}

static bool perform(Canvas *c, VisitorKind kind, long long t) {
    switch (kind) {
        case FLOCK: return flock(c, t);
        case PLANE: return plane(c, t);
        case BALLOON: return balloon(c, t);
        case BATS: return bats(c, t);
        case FIREFLIES: return fireflies(c, t);
        case BANNER: return banner(c, t);
        case VULTURE: return vulture(c, t);
        case ABDUCTION: return abduction(c, t, false);
        case RETURN: return abduction(c, t, true);
        case CAPYBARA: return capybara(c, t);
        case KITE: return kite(c, t);
        case UMBRELLA: return umbrella(c, t);
        case CAT: return cat(c, t);
        case HERO: return hero(c, t);
        case PIGEON: return pigeon(c, t);
        case TOUCAN: return toucan(c, t);
        case SACI: return saci(c, t);
        case CARAMELO: return caramelo(c, t);
        case JUNINA: return junina(c, t);
        case WITCH: return witch(c, t);
        case SANTA: return santa(c, t);
        case ALIEN: return alien(c, t);
        case DRAGON: return dragon(c, t);
        case ASTRONAUT: return astronaut(c, t);
        case ROCKET: return rocket(c, t);
        case TURTLE: return turtle(c, t);
        case OWL: return owl(c, t);
        case NOBODY: case VISITOR_KINDS: break;
    }
    return false;
}

/* ---- Who comes next -------------------------------------------------- */

/* Common ones weigh 100. With a visit every quarter of an hour or so, 2 is
 * about once a week for a clock that never stops. */
int visitor_weight(VisitorKind kind, const Omens *o) {
    bool dark = o->night || o->dusk, day = !dark, dry = o->rain < 5;
    switch (kind) {
        case FLOCK: return day && dry ? 100 : 0;
        case PLANE: return 80;
        case BALLOON: return day && dry ? 70 : 0;
        case BATS: return o->dusk || (o->night && o->hour >= 18 && o->hour < 21) ? 120 : 0;
        case FIREFLIES: return o->night && dry ? 100 : 0;
        case BANNER: return day ? 70 : 0;
        case VULTURE: return day && dry ? 50 : 0;
        case ABDUCTION: return o->night ? 50 : 0;
        case CAPYBARA: return 60;
        case KITE: return day && dry ? 50 : 0;
        case UMBRELLA: return dry ? 0 : 200;
        case CAT: return 50;
        case HERO: return 40;
        case PIGEON: return day && dry ? 50 : 0;
        case TOUCAN: return day && dry ? 60 : 0;
        case SACI: return 40;
        case CARAMELO: return 60;
        case JUNINA: return o->month == 5 && dark && dry ? 150 : 0;
        case WITCH: return o->night && o->full_moon ? 10 : 0;
        case SANTA: return (o->month == 11 && o->day == 24 && o->hour >= 18) ||
                           (o->month == 11 && o->day == 25 && o->hour < 5) ? 500 : 0;
        case ALIEN: return o->night ? 2 : 0;
        case DRAGON: return day ? 2 : 0;
        case ASTRONAUT: return o->night ? 2 : 0;
        case TURTLE: return o->stuck ? 150 : 0;
        case OWL: return o->hour < 5 ? 250 : 0;
        /* The cow comes back on her own, and rockets follow finished tasks. */
        case RETURN: case ROCKET: case NOBODY: case VISITOR_KINDS: break;
    }
    return 0;
}

static VisitorKind choose(const Omens *o, unsigned seed) {
    int total = 0;
    for (int k = 0; k < VISITOR_KINDS; k++) total += visitor_weight((VisitorKind)k, o);
    if (total <= 0) return NOBODY;
    int ticket = (int)(seed % (unsigned)total);
    for (int k = 0; k < VISITOR_KINDS; k++) {
        ticket -= visitor_weight((VisitorKind)k, o);
        if (ticket < 0) return (VisitorKind)k;
    }
    return NOBODY;
}

Visitors *visitors_new(void) {
    Visitors *v = calloc(1, sizeof(*v));
    if (!v) return NULL;
    v->kind = v->called = NOBODY;
    v->done = -1;
    return v;
}

void visitors_free(Visitors *v) {
    if (!v) return;
    free(v->pixels);
    free(v);
}

void visitors_watch(Visitors *v, const char *panel) {
    const char *counts = panel ? strstr(panel, "status ") : NULL;
    const char *done = counts ? strstr(counts, " D:") : NULL;
    int total;
    /* A failed update says nothing about the tasks. */
    if (!v || !done || sscanf(done, " D:%d", &total) != 1) return;

    char root[sizeof(v->root)] = "";
    const char *line = strstr(panel, "root:");
    if (line) snprintf(root, sizeof(root), "%.*s", (int)strcspn(line, "\n"), line);
    bool same = v->done >= 0 && !strcmp(root, v->root);
    if (same && total > v->done) v->rockets = smaller(3, v->rockets + total - v->done);
    if (!same) v->rockets = 0;
    v->done = total;
    memcpy(v->root, root, sizeof(root));

    /* "I: TASK · HH:MM:SS · agent" */
    v->stuck = false;
    for (line = panel; line; line = strchr(line, '\n'), line = line ? line + 1 : NULL) {
        int hours, minutes, seconds;
        const char *clock = strncmp(line, "I: ", 3) ? NULL : strstr(line, " · ");
        const char *end = strchr(line, '\n');
        if (clock && (!end || clock < end) &&
            sscanf(clock + strlen(" · "), "%d:%2d:%2d", &hours, &minutes, &seconds) == 3 && hours >= 4)
            v->stuck = true;
    }
}

void visitors_start(Visitors *v, VisitorKind kind, long long ms, unsigned seed) {
    if (!v) return;
    v->kind = kind;
    v->start = ms;
    v->seed = seed;
    if (kind == NOBODY) return;
    v->mirror = v->met ? !v->mirror : seed >> 5 & 1;
    v->met = true;
}

void visitors_call(Visitors *v, long long ms) {
    if (!v) return;
    /* The best one first, then the rest in order. */
    v->called = v->called == NOBODY ? ROCKET : (VisitorKind)((v->called + 1) % VISITOR_KINDS);
    visitors_start(v, v->called, ms, noise((unsigned)ms));
}

VisitorKind visitors_current(const Visitors *v) { return v ? v->kind : NOBODY; }

int visitors_interval(const Visitors *v) {
    if (!v || v->kind == NOBODY) return 0;
    return v->kind == ROCKET || v->kind == HERO ? 50 : 100;
}

bool visitors_fit(int cols, int height) { return cols >= 80 && height >= 17; }

static void invite(Visitors *v, const Scene *s, const struct tm *now, long long ms) {
    unsigned seed = noise((unsigned)(ms / 100) ^ 0xb1cdu);
    if (v->rockets > 0) {
        /* Good news does not wait for whoever is passing by. */
        if (v->kind == ROCKET) return;
        v->rockets--;
        visitors_start(v, ROCKET, ms, seed);
    } else if (v->kind == NOBODY && v->cow_back && ms >= v->cow_back) {
        v->cow_back = 0;
        visitors_start(v, RETURN, ms, seed);
    } else if (v->kind == NOBODY && ms >= v->next) {
        int stars = star_share(s->sky);
        Omens o = {.hour = now->tm_hour, .weekday = now->tm_wday, .month = now->tm_mon,
                   .day = now->tm_mday, .night = stars >= 80,
                   .dusk = stars < 80 && (s->sky.from == DUSK || s->sky.to == DUSK),
                   .full_moon = !s->sun && s->sky.gray < 40 && fabs(s->weather.moon - 0.5) < 0.07,
                   .rain = s->weather.rain, .stuck = v->stuck};
        visitors_start(v, choose(&o, seed), ms, noise(seed));
    }
}

static long long pause_after(long long ms) {
    return ms + 10 * 60000 + noise((unsigned)ms) % (10 * 60000);
}

void visitors_update(Visitors *v, Scene *s, const Digits *d, const struct tm *now,
                     long long ms, bool spontaneous) {
    if (!v) return;
    if (!s->weather.animate || !visitors_fit(s->cols, s->height) || d->scale < 1) {
        v->kind = NOBODY;
        v->rockets = 0;
        return;
    }
    /* Say hello a couple of minutes after opening. */
    if (!v->next || v->next - ms > 25 * 60000) v->next = ms + 2 * 60000;
    if (spontaneous) invite(v, s, now, ms);
    else v->rockets = 0;
    if (v->kind == NOBODY) return;

    int w = s->cols, h = 2 * s->height;
    if (w * h > v->capacity) {
        ScenePixel *bigger = realloc(v->pixels, (size_t)(w * h) * sizeof(*bigger));
        if (!bigger) { v->kind = NOBODY; return; }
        v->pixels = bigger;
        v->capacity = w * h;
    }
    memset(v->pixels, 0, (size_t)(w * h) * sizeof(*v->pixels));
    bool dark = luminance(sky_color(s->sky, s->height / 3, s->height)) < 0.18;
    Canvas c = {.px = v->pixels, .w = w, .h = h, .front = true, 
                /* The launch pad has floodlights. */
                .shade = v->kind == ROCKET ? 0 : star_share(s->sky) * 22 / 100,
                .outline = dark ? (ColorRgb){168, 158, 196} : (ColorRgb){44, 46, 66},
                .scene = s, .digits = d, .now = now, .seed = v->seed,
                .mirror = v->mirror};
    long long t = ms - v->start;
    if (t >= 0 && perform(&c, v->kind, t)) {
        s->visitors = v->pixels;
        return;
    }
    if (v->kind == ABDUCTION) v->cow_back = ms + 2 * 60000 + v->seed % 120000;
    v->kind = NOBODY;
    v->next = pause_after(ms);
}
