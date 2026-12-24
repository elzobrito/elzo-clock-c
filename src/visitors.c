#include "stage.h"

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
    Birthday birthdays[ECLOCK_MAX_BIRTHDAYS];
    int birthday_count;
    bool hurry, seen[VISITOR_KINDS];
    unsigned visits, turns[VISITOR_KINDS];
    int punctual;             /* last day someone came on the dot */
};

/* ---- Drawings -------------------------------------------------------- */

Art BIRD_UP = {"S...S", "SS.SS", "..S..", NULL};
Art BIRD_DOWN = {"..S..", ".SSS.", "S...S", NULL};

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
Art PERCHED = {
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
Art CAPYBARA_A = {
    ".........dd...", "........bbbbbb", "........bbkbbb", ".bbbbbbbbbbbbd", "bbbbbbbbbbbbbd",
    "bbbbbbbbbbbb..", "bbbbbbbbbbb...", ".bbbbbbbbb....", "..d.d..d.d....", NULL
};
Art CAPYBARA_B = {
    ".........dd...", "........bbbbbb", "........bbkbbb", ".bbbbbbbbbbbbd", "bbbbbbbbbbbbbd",
    "bbbbbbbbbbbb..", "bbbbbbbbbbb...", ".bbbbbbbbb....", ".d.d....d.d...", NULL
};
Art CHICK = {".yy.", ".yko", "yyy.", NULL};
Art BOY_A = {
    "..ddd.s", "..dss.r", "..sss.r", ".rrrrr.", "sr.rr..", "..rrr..", "..nnn..",
    ".nn.nn.", "nn...n.", "k....kk", NULL
};
Art BOY_B = {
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
Art CAT_WALK_A = {
    "o........o.o", "o........ooo", "oo.......kok", ".oooooooooop", "..oBooBoooo.",
    "..o.o...o.o.", "..w.w...w.w.", NULL
};
Art CAT_WALK_B = {
    ".o.......o.o", "o........ooo", "oo.......kok", ".oooooooooop", "..oBooBoooo.",
    "...oo...oo..", "...ww...ww..", NULL
};
Art CAT_SLEEP = {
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
    "....rrr....", "...rrrrr...", "..rrrrrrr..", "..bbbbbbb..", "..bwkbwkb..", "..bbbbbbb.d", "...bdddbyyd",
    "....bbb....", "..bbbbbbb..", ".bbbbbbbbb.", ".b.rrrrr.b.", "...rrrrr...", "....bb.....", "....bb.....",
    "....bb.....", "....bbb....", NULL
};
/* His only leg stretched out and his eyes going around. */
static Art SACI_DIZZY = {
    "...rrrr.....", "..rrrrrr....", "..rrrrrrr...", "..bbbbbbb...", "..bkwbkwb...", "..bbbbbbb...", "...bbkbb....",
    "....bbb.....", "..bbbbbbb...", ".bbbbbbbbb..", ".b.rrrrr.b..", ".b.rrrrbbbbb", NULL
};
/* A blonde alligator, just like in the lullaby. */
static Art CUCA_A = {
    "...yyyyyy.......", "..yyyyyyyy......", ".yyyyyyyyy......", ".yyyeewkee......", ".yyyeeeeeeeee.E.",
    ".yyyeeeeeeeeeee.", ".yyyeewewewewe..", ".yyyyeeeeeeeee..", ".yyymmmm........", "..ymmmmmm.......",
    "..mmmmmmee......", "..mmmmmm.eee....", "..mmmmmm........", ".mmmmmmmm.......", "emmmmmmmmm......",
    "eemmmmmmmm......", ".eee..eee.......", "..EE...EE.......", NULL
};
static Art CUCA_B = {
    "...yyyyyy.......", "..yyyyyyyy......", ".yyyyyyyyy......", ".yyyeewkee......", ".yyyeeeeeeeee.E.",
    ".yyyeeeeeeeeeee.", ".yyyeewewewewe..", ".yyyyeeeeeeeee..", ".yyymmmm........", "..ymmmmmm.......",
    "..mmmmmmee......", "..mmmmmm.eee....", "..mmmmmm........", ".mmmmmmmm.......", "emmmmmmmmm......",
    "eemmmmmmmm......", ".ee.eeee........", "....EEEE........", NULL
};
static Art TINY_BIRD_A = {"y....", "yyyko", ".yyy.", NULL};
static Art TINY_BIRD_B = {".yyko", "yyyy.", "..y..", NULL};
static Art MOTORBIKE = {
    "......rrr.......", "yyyy..rcc.......", "yyyy..rrr.......", "yyyynnnnsss.....",
    "yyyynnnn...K....", "rrrrnnnnrrrrK...", "..rrrrrrrrrrr...", ".KKK.ggggg.KKK..",
    "KgggK.....KgggK.", "KgggK.....KgggK.", ".KKK.......KKK..", NULL
};
Art DOG_A = {
    "B........B.B..", ".B.......BBB..", ".BB......BkBBk", "..BBBBBBBBBBp.", "..BBBBBBBBB...",
    "..BBBBBBBB....", ".B.B....B.B...", "B...B..B...B..", NULL
};
Art DOG_B = {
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
static Art WITCH_DOWN = {
    "..e............", ".eke..mm.......", "oeeemmmmmmmm.k.", "oommmmmmmmmmkk.", NULL
};
static Art WITCH_HAT = {"..m..", "..mm.", ".mmm.", "mmmmm", NULL};
static Art BROKEN_BROOM = {".....b.", "yyy.b..", "yyybb..", "yy...bb", NULL};
static Art STRETCHER = {"wwwwwwwwwwwwwww", "ggggggggggggggg", "...g.......g...", "..g.g.....g.g..", "..kk......kk...", NULL};
static Art NURSE_A = {
    "..wwww.", "..wrww.", "..dsks.", "..ssss.", ".wwwww.", ".wwwwss", ".wwrww.", "..www..", "..ccc..", ".cc.cc.",
    "k....kk", NULL
};
static Art NURSE_B = {
    "..wwww.", "..wrww.", "..dsks.", "..ssss.", ".wwwww.", ".wwwwss", ".wwrww.", "..www..", "..ccc..", "...cc..",
    "...kk..", NULL
};
static Art AMBULANCE = {
    "wwwwwwwwwwwwwwwwwwwww.........", "wwwwwwwwwwwwwwwwwwwwwww.......", "wccccccwwwwrrwwwwwwwcccw......",
    "wccccccwwwwrrwwwwwwwccccw.....", "wccccccwwrrrrrrwwwwwcddccw....", "wwwwwwwwwrrrrrrwwwwwwsswwwwww.",
    "wwwwwwwwwwwrrwwwwwwwwwwwwwwwww", "wwwwwwwwwwwrrwwwwwwwwwwwwwwwwy", "rrrrrrrrrrrrrrrrrrrrrrrrrrrrrr",
    "wwwwwwwwwwwwwwwwwwwwwwwwwwwwww", "gwwwKKKwwwwwwwwwwwwwKKKwwwwwgg", "...KkkkK...........KkkkK......",
    "...KkgkK...........KkgkK......", "....KKK.............KKK.......", NULL
};
static Art SLEIGH = {
    ".......rrr.....", "......rrrrw....", "..bb..sksk.....", ".bbbb.wwww.....",
    ".bbbb.rwwrr....", "r.bbbrrrrrrss..", "rrrrrrrrrrrr..r", "ryrryrryrryrrrr",
    ".rrrrrrrrrrrrr.", "..y...y...y..y.", "yyyyyyyyyyyyyy.", NULL
};
static Art EMPTY_SLEIGH = {
    "..bb...........", ".bbbb..........", ".bbbb..........", "r.bb........r..", "rrrrrrrrrrrr..r",
    "ryrryrryrryrrrr", ".rrrrrrrrrrrrr.", "..y...y...y..y.", "yyyyyyyyyyyyyy.", NULL
};
static Art GIFT = {".y.y.", "..y..", "eeyee", "eeyee", "eeyee", NULL};
static Art SANTA_A = {
    "...rrr....", "..rrrrr...", ".wrrrrrr..", "..wwwwww..", "..ssksk...", "..wsssss..", "..wwwwww..", ".rrwwwwr..",
    "rrrrwwrrr.", "rrrrrrrrr.", "srrrrrrrs.", ".kkkkyyk..", ".rrrrrrr..", "..rr..rr..", ".kkk..kkk.", NULL
};
static Art SANTA_B = {
    "...rrr....", "..rrrrr...", ".wrrrrrr..", "..wwwwww..", "..ssksk...", "..wsssss..", "..wwwwww..", ".rrwwwwr..",
    "rrrrwwrrr.", "rrrrrrrrr.", "srrrrrrrs.", ".kkkkyyk..", ".rrrrrrr..", "...rrrr...", "...kkkkk..", NULL
};
/* Only what does not fit into the chimney. */
static Art SANTA_STUCK = {
    "...rrr....", "..rrrrr...", ".wrrrrrr..", "..wwwwww..", "..ssksk...", "s.wsssss.s", "r.wwwwww.r", "rrrwwwwrrr",
    ".rrrwwrrr.", ".rrrrrrrr.", ".rrrrrrrr.", ".kkkkyykk.", NULL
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
    static const char *const words[] = {
        "BEBA ÁGUA", "FUNCIONA NA MINHA MÁQUINA", "ESSA REUNIÃO PODIA SER UM E-MAIL", "JÁ SALVOU?",
        "NÃO MEXE QUE TÁ FUNCIONANDO", "TÔ CHEGANDO! (SAINDO DO BANHO)", "É BISCOITO OU BOLACHA?",
        "O CAFÉ ACABOU. BOA SORTE", "SEGUNDA EU COMEÇO A DIETA", "SEU PACOTE SAIU DE CURITIBA",
        "VENDO FUSCA 78, ÚNICO DONO", "SÓ MAIS UM EPISÓDIO", "QUEM PEGOU MEU POTE?",
        "ARRUMA ESSA POSTURA!", "O SALÁRIO CAIU. E NÃO LEVANTOU", "ALGUÉM VIU MEU CARREGADOR?",
        "NA VOLTA A GENTE COMPRA", "LEVA UM CASACO!", "JÁ TENTOU REINICIAR?", "MÃE, TÔ NO CÉU!"
    };
    /* Always leftwards, so that the sentence starts from its beginning. */
    c->mirror = true;
    const char *s = c->now->tm_wday == 5 && c->turn % 3 == 0 ? "SEXTOU!" : words[c->turn % COUNT(words)];
    int w = text_width(s) + 6, x = at(t, 13) - 13, y = altitude(c, 8);
    int tall = text_height(s) > 7 ? 9 : 8;
    if (tall > 8) y = smaller(y, c->h - tall);
    stamp(c, PROP, x, y + 1);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 2 : 5), 'K', 100);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 3 : 4), 'K', 100);
    for (int i = 1; i < 6; i++) dot(c, x - i, y + 4, 'K', 100);
    int left = x - 5 - w;
    box(c, left, y, w, tall, 'w', 100);
    text(c, s, left + 3, y + 1, 'r');
    /* A tail that flaps. */
    for (int j = 0; j < tall; j++)
        for (int i = 1; i <= 4; i++)
            if (abs(2 * j - tall + 1) / 2 >= i - frame(t, 200, 2)) dot(c, left - i, y + j, 'r', 100);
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

static void whirlwind(Canvas *c, int x, int y, double force, long long t) {
    for (int j = 0; j < 17; j++) {
        int half = (int)((2 + j * 7 / 16) * (0.6 + force * 0.4)), sway = wave(t + j * 70, 800, 1);
        for (int i = -half; i <= half; i++) {
            int phase = (int)((i + j * 3 + t / 45) % 7 + 7) % 7;
            if (phase < 3) dot(c, x + i + sway, y + j, phase ? 'w' : 'B', (int)(55 * force));
        }
    }
    for (int i = 0; i < 5; i++) {
        unsigned leaf = noise((unsigned)i + 40u);
        dot(c, x + wave(t + leaf % 900, 900, 11), y + 2 + i * 3, i & 1 ? 'e' : 'B', (int)(100 * force));
    }
}

/* They go around the head, behind it half of the time. */
static void dizzy_birds(Canvas *c, int x, int y, long long t, bool behind) {
    for (int i = 0; i < 3; i++) {
        long long own = t + i * 600;
        long long turn = own % 1800;
        if ((turn >= 900) != behind) continue;
        double angle = (double)turn * 6.2831853 / 1800;
        turned(c, frame(own, 130, 2) ? TINY_BIRD_A : TINY_BIRD_B, x - 2 + (int)lround(8 * cos(angle)),
               y - (int)lround(1.6 * sin(angle)), !behind, 0);
    }
}

/* Lights, and once she is in, her face at the window and what is left of the broom. */
static void ambulance(Canvas *c, int x, int y, bool aboard, long long t) {
    if (aboard) box(c, x + 2, y + 15, 13, 1, 'b', 100), box(c, x + 1, y + 14, 3, 3, 'y', 100);
    stamp(c, AMBULANCE, x, y);
    bool red = frame(t, 180, 2);
    box(c, x + 16, y + 14, 2, 2, red ? '!' : 'r', 100);
    box(c, x + 18, y + 14, 2, 2, red ? 'n' : 'c', 100);
    if (!aboard) return;
    box(c, x + 2, y + 9, 4, 2, 'e', 100);
    box(c, x + 2, y + 11, 4, 1, 'm', 100);
    dot(c, x + 4, y + 10, 'k', 100);
    dot(c, x + 6, y + 9 + frame(t, 250, 2), 'e', 100);
}

/* The other witch falls off her broom, and help is on the way. */
static bool rescue(Canvas *c, long long t) {
    const int x = ground(c) ? c->w * 42 / 100 : larger(12, smaller(c->scene->side / 2, 34)), rear = x + 30;
    /* Nobody would see the fall behind the digits. */
    const int under = c->digits->top - 10 * c->digits->scale - 13;
    const int floor = footing(c, x, 15), high = larger(floor, under > floor + 6 ? under : altitude(c, 11));
    const long long hit = (x + 17) * 1000LL / 20, land = hit + 1200, call = land + 2600;
    const long long park = call + (rear + 34) * 1000LL / 32, out = park + 1100, reach = out + 3400;
    const long long lift = reach + 900, ready = lift + 1300, back = ready + 3400, shut = back + 1700;

    if (t < land) {
        int wx = smaller(at(t, 20) - 17, x);
        double f = between(t, hit, land);
        for (int i = 0; i < 9 && t > hit - 1500; i++)
            dot(c, wx - i * 2, slide(high, floor, f * f) + 2 + i + (int)(noise((unsigned)i + (unsigned)(t / 150)) % 3), i & 1 ? 'K' : 'g', 95 - i * 9);
        if (t < hit) stamp(c, WITCH_ART, wx, high + wave(t, t > hit - 1500 ? 300 : 2300, 1));
        else turned(c, WITCH_ART, wx, slide(high, floor, f * f), false, frame(t - hit, 200, 4));
        if (t > hit - 1300) bubble(c, t < hit ? "IH, FALHOU!" : "AAAAAAH!", wx + 20, high);
        return true;
    }

    int ax = t < park ? at(larger(0, (int)(t - call)), 32) - 34 : t < shut ? rear : rear + at(t - shut, 24);
    int ay = footing(c, ax, 30);
    bool driving = t > call && (t < park || t > shut);
    if (t < park) ambulance(c, ax, ay + (driving && frame(t, 150, 2)), false, t);

    if (t < ready) {
        if (t < lift) stamp(c, WITCH_HAT, x + 16, floor);
        if (t < lift) stamp(c, BROKEN_BROOM, x + 22, floor);
        if (t < lift) stamp(c, WITCH_DOWN, x, floor);
        for (int i = 0; i < 3 && t < lift; i++) {
            double turn = (double)((t + i * 500) % 1500) * 6.2831853 / 1500;
            dot(c, x + 2 + (int)lround(4 * cos(turn)), floor + 6 + (int)lround(sin(turn)), '*', 100);
        }
        if (t < land + 500)
            for (int i = 0; i < 10; i++) dot(c, x + 7 + (i & 1 ? 1 : -1) * (5 + i + (int)(t - land) / 90), floor + i % 3, 'g', 80);
        if (t < call) bubble(c, t < land + 700 ? "PLOFT!" : "AI, MINHAS COSTAS!", x + 18, ground(c) ? floor + 5 : floor);
    }

    if (t > park + 300 && t < shut - 400) {
        /* The back door is open, with a ramp of light. */
        box(c, rear - 2, ay + 4, 2, 9, 'g', 100);
        box(c, rear - 2, ay + 4, 1, 9, 'w', 100);
    }
    if (t > out && t < back + 900) {
        double go = t < ready ? 1 - between(t, out + 900, reach) : between(t, ready, back);
        int sx = slide(x, rear + 3, go), nx = sx - 8;
        int up = smaller(4, larger(0, sx - (rear - 12)) / 3), sy = footing(c, sx, 15) + up;
        bool walking = (t > out + 900 && t < reach) || t > ready;
        if (t > back) nx += at(t - back, 14);
        stamp(c, STRETCHER, sx, sy);
        if (t > lift) {
            double f = between(t, lift, lift + 800);
            int wy = slide(floor, sy + 5, f) + (int)lround(4 * f * (1 - f) * 4);
            stamp(c, WITCH_DOWN, sx, wy);
            stamp(c, WITCH_HAT, sx + 5, wy + 1);
        }
        int hop = t < out + 500 ? slide(4, 0, between(t, out, out + 500)) : t > back ? 4 : 0;
        turned(c, walking && frame(t, 220, 2) ? NURSE_B : NURSE_A, nx, footing(c, nx, 7) + hop, t < reach, 0);
        if (t > reach && t < ready) {
            const char *words = t < lift ? "CALMA, DONA BRUXA" : "1, 2, 3 E JÁ!";
            if (nx > bubble_width(words) + 3) say(c, words, nx, floor);
            else bubble(c, words, rear + 32, floor);
        }
    }
    if (t >= park) ambulance(c, ax, ay + (driving && frame(t, 150, 2)), t > back + 900, t);
    if (driving && t < park) bubble(c, "UÓ UÓ UÓ", ax + 32, ay);
    if (t > shut) say(c, "HOJE NÃO VOA MAIS!", ax, ay);
    return ax - 125 < c->w;
}

/* He spins too much for his own good, and the Cuca takes him home. */
static bool saci(Canvas *c, long long t) {
    int stop = ground(c) ? c->w * 35 / 100 : larger(20, smaller(c->scene->side * 3 / 4, 50));
    const long long still = (stop + 16) * 1000LL / 17, faint = still + 3600, help = faint + 3000;
    const long long there = help + (stop + 1) * 1000LL / 17, up = there + 2600;
    int walked = t > up ? at(t - up, 10) : 0;
    int x = t < still ? at(t, 17) - 16 : stop + walked, y = footing(c, x, 11);

    if (t < still) {
        turned(c, SACI_ART, x, y + 1 + abs(wave(t, 900, 1)), frame(t, 170, 2), 0);
        whirlwind(c, x + 5, y, 1, t);
    } else if (t < faint) {
        /* The wind dies down and there he is. */
        double wind = 1 - between(t, still, still + 1300);
        int sway = wind > 0 ? 0 : wave(t - still - 1300, 1000, 3);
        stamp(c, SACI_ART, x + sway, y);
        if (wind > 0) whirlwind(c, x + 5, y, wind, t);
        else bubble(c, "TÔ TONTO...", x + 16, y);
    } else if (t < faint + 1100) {
        /* Flat on his back. */
        turned(c, SACI_ART, x - 3, y, false, 1);
        for (int i = 0; i < 8; i++) {
            int far = (int)((t - faint) / 90);
            dot(c, x + 5 + (i & 1 ? 1 : -1) * (6 + far * (i + 3) / 9), y + i % 3, 'g', 90 - far * 7);
        }
        bubble(c, "PLOFT!", x + 18, y);
    } else if (t < up) {
        dizzy_birds(c, x + 5, y + 13, t, true);
        stamp(c, SACI_DIZZY, x, y);
        dizzy_birds(c, x + 5, y + 13, t, false);
    }

    if (t > help) {
        int cuca = t < there ? at(t - help, 17) - 16 : x - 15, cy = footing(c, cuca, 13);
        bool stepping = (t < there || t > up) && frame(t, 230, 2);
        stamp(c, stepping ? CUCA_B : CUCA_A, cuca, cy);
        if (t > there && t < up) bubble(c, "DE NOVO, SACI?", x + 16, y);
        if (t > up) {
            /* Hopping along on her arm. */
            stamp(c, SACI_ART, x, y + frame(t, 230, 2) * 2);
            if (t < up + 4500) bubble(c, "VALEU, CUCA!", x + 15, y);
        }
    }
    return x - 16 < c->w;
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

/* Sleigh and two reindeer, 45 columns from end to end. */
#define TEAM 45

static void team(Canvas *c, long long t, int x, int y, bool left, bool aboard, bool gift, bool flying) {
    int bob = flying ? wave(t, 1500, 1) : 0;
    if (flying)
        for (int i = 0; i < 20; i++) {
            unsigned own = noise((unsigned)i + (unsigned)(t / 260) * 31u);
            int far = (int)(own % 24);
            dot(c, left ? x + TEAM + far : x - far, y + (int)(own / 40 % 7), i % 3 ? '*' : 'w', 90 - far * 3);
        }
    turned(c, aboard ? SLEIGH : EMPTY_SLEIGH, left ? x + TEAM - 15 : x, y + bob, left, 0);
    for (int i = 0; i < 2; i++) {
        int ox = 20 + i * 14, ry = y + (flying ? 1 + i + wave(t + 300 + i * 200, 1500, 1) : 0);
        for (int k = -5; k < 2; k++) dot(c, left ? x + TEAM - 1 - ox - k : x + ox + k, ry + 3, 'B', 100);
        turned(c, !flying || frame(t + i * 130, 260, 2) ? REINDEER_A : REINDEER_B, left ? x + TEAM - ox - 11 : x + ox, ry, left, 0);
        if (i) dot(c, left ? x + TEAM - 11 - ox : x + ox + 10, ry + 4, '!', 100);
    }
    if (gift) turned(c, GIFT, left ? x + TEAM - 16 : x + 11, y + 5 + bob, left, 0);
}

/* Beside somebody, but never where the digits would cover the words: on the
 * other side when there is room, or else right above or below them. */
static void remark(Canvas *c, const char *s, int x, int other, int y) {
    const Digits *d = c->digits;
    int w = bubble_width(s), h = text_height(s), bottom = d->top - 10 * d->scale;
    x = larger(0, smaller(x, c->w - w));
    y = smaller(y, c->h - h);
    if (x + w > d->x && x < c->w - d->x && y < d->top && y + h > bottom) {
        if (other >= 0 && other + w <= d->x) x = other;
        else if (d->top - y <= 5 && d->top + h <= c->h) y = d->top;
        /* The date takes the first rows under them. */
        else if (bottom - h >= ground(c)) y = larger(ground(c), bottom - h - 4);
    }
    bubble(c, s, x, y);
}

static void grumble(Canvas *c, const char *s, int x, int y) {
    remark(c, s, x + 12, x - 3 - bubble_width(s), y);
}

/* Under the sleigh, or over it when it flies too low. */
static int clear(const Canvas *c, int y) { return y - 10 >= ground(c) ? y - 10 : y + 13; }

/* Too much panettone for such a chimney. */
static bool chimney(Canvas *c, long long t) {
    const long long arrive = 4200, land = 6000, leap = 7600, roof = 8500, enter = 10000, pop = 15000, down = 17800,
                    walk = 18700, aboard = 19700, away = 20400, recall = 23200, back = 25600;
    /* The one in the valley stays where it is. Otherwise he brings his own. */
    int home = scene_cabin(c->scene), foot = ECLOCK_CABIN_FOOT, low = 1;
    bool own = home < 0;
    if (own) {
        home = larger(3, smaller(c->scene->side - 16, c->w - 80));
        foot = footing(c, home, 15);
    } else {
        c->mirror = false;
    }
    const int park = home + 27, top = foot + 9, porch = home + 16, perch = home + 8;
    if (own) low = footing(c, park, TEAM);
    const int yard = own ? footing(c, porch, 10) : 2;
    /* Between the roof and the digits, or else behind them. */
    int fly = smaller(top + 24, c->digits->top - 10 * c->digits->scale - 18);
    if (fly < top + 8) fly = smaller(top + 24, c->h - 13);
    const int stop = larger(park, smaller(park + 45, c->w - TEAM - 3));
    /* Thrown a little early, so that it flies into the chimney. */
    const int speed = 20, aim = home - 8;
    const long long drop = back + (stop - aim) * 1000LL / speed, hit = drop + 1200;
    /* One at a time where both bubbles would share the same corner. */
    const long long wishes = hit + (own ? 3100 : 500);
    const long long over = larger((int)(wishes + 3700), (int)(back + (stop + TEAM + 26) * 1000LL / speed));

    if (own) {
        double show = between(t, 0, 900) * (1 - between(t, over - 900, over));
        dressed(c, scene_cabin_art, home, slide(-11, foot, show), star_share(c->scene->sky) > 30 ? "l*" : "lc");
    }

    /* The sleigh. */
    bool in = t < land + 500 || t >= aboard;
    if (t < away) {
        double u = 1 - smaller((int)t, (int)arrive) / (double)arrive;
        int x = slide(park, -TEAM - 2, u * u), y = slide(fly, low, between(t, arrive - 300, land));
        team(c, t, x, y, false, in, true, t < land);
        const char *laugh = "HO HO HO!";
        bool room = x + TEAM + 2 + bubble_width(laugh) <= c->w;
        if (t > 1800 && t < land) remark(c, laugh, x + TEAM + 2, -1, room ? y + 4 : clear(c, y));
    } else if (t < back) {
        double f = between(t, away, recall);
        int x = slide(park, stop, f), y = slide(low, fly, between(t, away, recall - 600));
        team(c, t, x, y, false, true, true, true);
        const char *oops = "EITA! O PRESENTE!";
        int behind = x - 3 - bubble_width(oops);
        if (t > recall + 200) remark(c, oops, behind >= 0 ? behind : x - 28, -1, behind >= 0 ? y + 4 : clear(c, y));
    } else {
        int x = stop - at(t - back, speed);
        team(c, t, x, fly, true, true, t < drop, true);
        if (t > wishes) remark(c, "FELIZ NATAL!", x + TEAM + 4, -1, fly + 3);
    }

    /* What everybody forgot. */
    if (t >= drop && t < hit) {
        double f = (double)(t - drop) / (double)(hit - drop);
        int x = slide(aim + TEAM - 16, home + 11, f), y = slide(fly + 5, top - 1, f * f);
        turned(c, GIFT, x, y, false, f < 0.8 ? frame(t, 170, 4) : 0);
    }
    if (t >= hit && t < hit + 1500) {
        int age = (int)(t - hit) / 120;
        for (int i = 0; i < 12; i++) {
            unsigned r = noise((unsigned)i + 40u);
            dot(c, home + 12 + ((int)(r % 7) - 3) * age / 6, top + (int)(r / 9 % 5) + age * 2 / 3, i % 2 ? 'K' : 'g', 95 - age * 7);
        }
    }
    if (t > hit + 700 && t < hit + 3000) remark(c, "OBA!", home + 17, home - 2 - bubble_width("OBA!"), foot + 3);

    /* Santa on foot. */
    if (in) return t < over;
    int x, y;
    bool left = false;
    const char *const *art = SANTA_A;
    if (t < leap) {
        double f = between(t, land + 500, leap - 200);
        x = slide(park + 3, porch, f);
        y = slide(low + 3, yard, between(t, land + 500, land + 900));
        left = true;
        if (f < 1 && frame(t, 150, 2)) art = SANTA_B;
    } else if (t < roof || (t >= down && t < walk)) {
        bool up = t < roof;
        double f = up ? (double)(t - leap) / (double)(roof - leap) : 1 - (double)(t - down) / (double)(walk - down);
        x = slide(porch, perch, f);
        y = slide(yard, top, f) + (int)lround(28 * f * (1 - f));
        left = up;
        art = SANTA_B;
    } else if (t < enter) {
        x = perch;
        y = top;
        if (t > roof + 200) grumble(c, "É AQUI!", perch, top + 4);
    } else if (t < pop) {
        /* The belly has other plans. */
        x = perch + (t > enter + 700 ? wave(t, 260, 1) : 0);
        y = top + (t < enter + 250) * 2;
        art = SANTA_STUCK;
        if (t > enter + 500) grumble(c, t < enter + 2500 ? "ENTALEI!" : "É O PANETONE!", perch, top + 4);
        for (int i = 0; t > enter + 700 && i < 3; i++)
            dot(c, perch + (i & 1 ? 10 : -1), top + 5 + i * 2 + frame(t, 200, 2), 'c', 100);
    } else if (t < down) {
        double f = (double)smaller((int)(t - pop), 800) / 800;
        x = perch;
        y = top + (int)lround(4 * smaller(10, larger(0, c->h - top - 15)) * f * (1 - f));
        if (f < 1) art = SANTA_B;
        else if (t > pop + 1000) grumble(c, "DESISTO!", perch, top + 4);
    } else {
        double f = between(t, walk, aboard);
        x = slide(porch, park + 3, f);
        y = slide(yard, low + 3, between(t, aboard - 350, aboard));
        if (frame(t, 150, 2)) art = SANTA_B;
    }
    turned(c, art, x, y, left, 0);
    return true;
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
/* On the open field when it is in sight, otherwise among the trees. */
static int launch_ground(Canvas *c, int x, int w) {
    int low = ground(c) / 3;
    if (!low) return footing(c, x, w);
    box(c, x - 1, low - 1, w + 2, 1, 'g', 100);   /* concrete */
    return low;
}

static bool rocket(Canvas *c, long long t) {
    int side = c->scene->side, pad = larger(8, side * 2 / 5);
    int base = launch_ground(c, pad - 5, 11), landing = c->w - 1 - pad;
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
        int ground = launch_ground(c, landing - 7, 15);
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
        case RESCUE: return rescue(c, t);
        case DAYDREAM: case ARK: case PROM: case WISH: case CHOIR: return perform_meme(c, kind, t);
        case SANTA: return santa(c, t);
        case CHIMNEY: return chimney(c, t);
        case ALIEN: return alien(c, t);
        case DRAGON: return dragon(c, t);
        case ASTRONAUT: return astronaut(c, t);
        case ROCKET: return rocket(c, t);
        case TURTLE: return turtle(c, t);
        case OWL: return owl(c, t);
        case NOBODY: case VISITOR_KINDS: break;
        default: return kind < EGG_CAR ? perform_holiday(c, kind, t) : perform_daily(c, kind, t);
    }
    return false;
}

/* ---- Who comes next -------------------------------------------------- */

static int day_of_year(int year, int month, int day) {
    static const int before[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return before[month] + day + (leap && month > 1);
}

/* Gregorian Easter, by the anonymous algorithm. */
static int easter(int year) {
    int a = year % 19, b = year / 100, c = year % 100;
    int h = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30;
    int l = (32 + 2 * (b % 4) + 2 * (c / 4) - h - c % 4) % 7;
    int m = (a + 11 * h + 22 * l) / 451, n = h + l - 7 * m + 114;
    return day_of_year(year, n / 31 - 1, n % 31 + 1);
}

/* National holidays, those of São Paulo and a few other dates. */
static bool its_day(VisitorKind kind, const Omens *o) {
    int m = o->month + 1, d = o->day;
    int since = day_of_year(o->year, o->month, d) - easter(o->year);
    bool second_sunday = o->weekday == 0 && d >= 8 && d <= 14, awake = o->hour >= 7 && o->hour < 21;
    switch (kind) {
        case FIREWORKS: return m == 1 && d == 1 && o->hour < 2;
        case HAMMOCK: return m == 1 && d == 1 && o->hour >= 7;
        case BUS: return m == 1 && d == 25;
        case CARNIVAL: return since >= -50 && since <= -47;
        case REHEARSAL: return since == -2;
        case EASTER: return since == 0;
        case TOOTH: return m == 4 && d == 21;
        case DAY_OFF: return m == 5 && d == 1;
        case CARPET: return since == 60;
        case STEAM_TRAIN: return m == 7 && d == 9;
        case CRY: return m == 9 && d == 7;
        case TRAMPOLINE: return m == 10 && d == 12 && awake;
        case CANDLES: return m == 11 && d == 2;
        case MARSHAL: return m == 11 && d == 15;
        case CAPOEIRA: return m == 11 && d == 20;
        case BEACH_SANTA: return m == 12 && d == 25 && o->hour >= 5;
        case VALENTINES: return m == 6 && d == 12;
        case MOTHERS: return m == 5 && second_sunday;
        case FATHERS: return m == 8 && second_sunday;
        case PRANK: return m == 4 && d == 1;
        case PROGRAMMERS: return day_of_year(o->year, o->month, d) == 256;
        default: return false;
    }
}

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
        /* The whole day of Christmas Eve, and the small hours after it. */
        case CHIMNEY: return o->month == 11 && (o->day == 24 || (o->day == 25 && o->hour < 5)) ? 500 : 0;
        case SANTA: return (o->month == 11 && o->day == 24 && o->hour >= 18) ||
                           (o->month == 11 && o->day == 25 && o->hour < 5) ? 500 : 0;
        /* A carol nobody taught at school, until Christmas is over. */
        case CHOIR: return o->month == 11 && o->day <= 25 && o->hour >= 8 ? 200 : 0;
        case ALIEN: return o->night ? 2 : 0;
        case DRAGON: return day ? 2 : 0;
        case ASTRONAUT: return o->night ? 2 : 0;
        case TURTLE: return o->stuck ? 150 : 0;
        case OWL: return o->hour < 5 ? 250 : 0;
        case EGG_CAR: return o->hour >= 8 && o->hour < 13 ? 60 : 0;
        case GAS_TRUCK: return o->hour >= 9 && o->hour < 18 ? 40 : 0;
        case DELIVERY: return o->hour >= 18 && o->hour < 23 ? 60 : 0;
        case LATE_BUS: return o->weekday % 6 && ((o->hour >= 6 && o->hour < 9) || (o->hour >= 17 && o->hour < 19)) ? 80 : 0;
        case DRILL: return o->weekday == 6 && o->hour >= 7 && o->hour < 9 ? 300 : 0;
        case SLIPPER: return o->hour >= 8 && o->hour < 22 ? 40 : 0;
        case PARASOL: return day && dry ? 40 : 0;
        case ROACH: return o->night && dry && o->hour >= 18 ? 40 : 0;
        case BARBECUE: return o->weekday == 0 && o->hour >= 11 && o->hour < 17 ? 200 : 0;
        case CHEESE_BREAD: return o->hour == 16 ? 250 : 0;
        case CLOTHESLINE: return dry ? 0 : 150;
        case MONDAY: return o->weekday == 1 && o->hour >= 6 && o->hour < 10 ? 250 : 0;
        case BUG: return 40;
        case DUCK: return 35;
        case DEPLOY: return o->weekday == 5 && o->hour >= 14 && o->hour < 20 ? 150 : 0;
        case KEYBOARD: return 35;
        case MUNDIAL: return 90;
        case PAMONHA: return o->hour >= 14 && o->hour < 20 ? 60 : 0;
        case FOOTBALL: return day && dry ? 50 : 0;
        case SHOPPING: return o->hour >= 9 && o->hour < 21 ? 40 : 0;
        case VACUUM: return o->hour >= 8 && o->hour < 21 ? 45 : 0;
        case SIGNAL: return 40;
        case JOGGER: return dry && ((o->hour >= 5 && o->hour < 10) || (o->hour >= 17 && o->hour < 21)) ? 60 : 0;
        case ICE_CREAM: return day && dry ? 45 : 0;
        case MOSQUITO: return o->night ? 70 : 0;
        case SOFA: return o->hour >= 8 && o->hour < 20 ? 40 : 0;
        case QUEUE: return o->hour >= 9 && o->hour < 18 ? 45 : 0;
        case CHAPOLIN: return 80;
        case WEDNESDAY: return o->weekday == 3 && o->hour == 16 ? 300 : 0;
        case BIRTHDAY: return o->birthday && o->hour >= 6 ? 900 : 0;
        case SURPRISE: return o->surprise && o->hour >= 6 ? 900 : 0;
        case RESCUE: return 45;
        case DAYDREAM: return day && dry ? 50 : 0;
        case ARK: return dry ? 40 : 150;
        case PROM: case WISH: return 40;
        case FRIED_EGG: return o->heat >= 30 && dry && o->hour >= 8 && o->hour < 18 ? 200 : 0;
        /* The cow comes back on her own, and rockets follow finished tasks. */
        case RETURN: case ROCKET: case NOBODY: case VISITOR_KINDS: break;
        default: return its_day(kind, o) ? 500 : 0;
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

/* Everyone who could come now gets a turn before anybody comes back, but one
 * visit in five follows the odds, which favor holidays and birthdays. */
static VisitorKind draw_lots(Visitors *v, const Omens *o, unsigned seed) {
    if (v->visits++ % 5 == 4) return choose(o, seed);
    for (int again = 0; again < 2; again++) {
        int left = 0;
        for (int k = 0; k < VISITOR_KINDS; k++) left += !v->seen[k] && visitor_weight((VisitorKind)k, o);
        if (left) {
            int ticket = (int)(seed % (unsigned)left);
            for (int k = 0; k < VISITOR_KINDS; k++)
                if (!v->seen[k] && visitor_weight((VisitorKind)k, o) && ticket-- == 0) return (VisitorKind)k;
        }
        memset(v->seen, 0, sizeof(v->seen));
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

void visitors_birthdays(Visitors *v, const Birthday *list, int count) {
    if (!v) return;
    v->birthday_count = smaller(count, ECLOCK_MAX_BIRTHDAYS);
    memcpy(v->birthdays, list, (size_t)v->birthday_count * sizeof(*list));
}

static const Birthday *surprise(const Visitors *v, const struct tm *now) {
    /* Without a date, whoever has a party some day. */
    for (int i = 0; i < v->birthday_count; i++) {
        const Birthday *b = &v->birthdays[(v->seed / 3 + (unsigned)i) % (unsigned)v->birthday_count];
        if (b->surprise && (!now || (b->day == now->tm_mday && b->month == now->tm_mon + 1))) return b;
    }
    return NULL;
}

static const Birthday *birthday(const Visitors *v, const struct tm *now) {
    /* Twins, or namesakes of the day, take turns. */
    for (int i = 0; i < v->birthday_count; i++) {
        const Birthday *b = &v->birthdays[(v->seed / 3 + (unsigned)i) % (unsigned)v->birthday_count];
        if (b->day == now->tm_mday && b->month == now->tm_mon + 1) return b;
    }
    return NULL;
}

int visitors_lag(const Visitors *v, long long ms) {
    if (!v || v->kind != PRANK) return 0;
    long long ticks = ms / 1000 - (v->start + 2000) / 1000;
    return ticks >= 1 && ticks <= 3 ? (int)ticks * 2 : 0;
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
    v->seen[kind] = true;
    v->turns[kind] = v->turns[kind] ? v->turns[kind] + 1 : seed / 11 % 1000 + 1;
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
    switch (v->kind) {
        case ROCKET: case HERO: case FIREWORKS: case PROM: case WISH: case CHIMNEY: case CHOIR: return 50;
        default: return 100;
    }
}

bool visitors_fit(int cols, int height) { return cols >= 80 && height >= 17; }

/* These two do not wait for their turn. */
static VisitorKind on_the_dot(const struct tm *now) {
    if (now->tm_min) return NOBODY;
    if (now->tm_mon == 0 && now->tm_mday == 1 && now->tm_hour == 0) return FIREWORKS;
    return now->tm_wday == 3 && now->tm_hour == 16 ? WEDNESDAY : NOBODY;
}

static void invite(Visitors *v, const Scene *s, const struct tm *now, long long ms) {
    unsigned seed = noise((unsigned)(ms / 100) ^ 0xb1cdu);
    if (v->rockets > 0) {
        /* Good news does not wait for whoever is passing by. */
        if (v->kind == ROCKET) return;
        v->rockets--;
        visitors_start(v, ROCKET, ms, seed);
    } else if (v->kind != ROCKET && on_the_dot(now) != NOBODY && v->punctual != now->tm_year * 366 + now->tm_yday) {
        v->punctual = now->tm_year * 366 + now->tm_yday;
        visitors_start(v, on_the_dot(now), ms, seed);
    } else if (v->kind == NOBODY && v->cow_back && ms >= v->cow_back) {
        v->cow_back = 0;
        visitors_start(v, RETURN, ms, seed);
    } else if (v->kind == NOBODY && ms >= v->next) {
        int stars = star_share(s->sky);
        Omens o = {.hour = now->tm_hour, .weekday = now->tm_wday, .month = now->tm_mon,
                   .day = now->tm_mday, .year = now->tm_year + 1900,
                   .birthday = birthday(v, now) != NULL, .surprise = surprise(v, now) != NULL,
                   .night = stars >= 80,
                   /* The whole day fades to dusk, but only its end counts. */
                   .dusk = stars < 80 && (s->sky.from == DUSK || (s->sky.to == DUSK && s->sky.mix >= 50)),
                   .full_moon = !s->sun && s->sky.gray < 40 && fabs(s->weather.moon - 0.5) < 0.07,
                   .rain = s->weather.rain, .heat = s->weather.heat, .stuck = v->stuck};
        visitors_start(v, v->hurry ? draw_lots(v, &o, seed) : choose(&o, seed), ms, noise(seed));
        /* Nobody fits this moment, so ask again later. */
        if (v->kind == NOBODY) v->next = ms + 60000;
    }
}

static long long pause_after(long long ms) {
    return ms + 10 * 60000 + noise((unsigned)ms) % (10 * 60000);
}

void visitors_hurry(Visitors *v, bool on, long long ms) {
    if (!v) return;
    v->hurry = on;
    v->next = on ? ms + 2500 : pause_after(ms);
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
    const Birthday *star = birthday(v, now);
    if (!star && v->birthday_count) star = &v->birthdays[v->seed / 3 % (unsigned)v->birthday_count];
    if (v->kind == SURPRISE) {
        star = surprise(v, now);
        if (!star) star = surprise(v, NULL);
    }
    Canvas c = {.px = v->pixels, .w = w, .h = h, .front = true, 
                /* The launch pad has floodlights. */
                .shade = v->kind == ROCKET ? 0 : star_share(s->sky) * 22 / 100,
                .outline = dark ? (ColorRgb){168, 158, 196} : (ColorRgb){44, 46, 66},
                .scene = s, .digits = d, .now = now, .seed = v->seed,
                .mirror = v->mirror, .turn = v->turns[v->kind], .name = star ? star->name : ""};
    long long t = ms - v->start;
    if (t >= 0 && perform(&c, v->kind, t)) {
        s->visitors = v->pixels;
        return;
    }
    if (v->kind == ABDUCTION) v->cow_back = ms + 2 * 60000 + v->seed % 120000;
    v->kind = NOBODY;
    v->next = v->hurry ? ms + 3000 + v->seed % 4000 : pause_after(ms);
}
