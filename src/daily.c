#include "stage.h"

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ---- Drawings -------------------------------------------------------- */

static Art EGG_CAR_ART = {
    "......KKg...........", ".....KKKKg..........", "......KKg...........", ".wwwwwwwwww.........",
    ".wyywyywyww.........", ".BBBBBBBBBB.wwwww...", ".wyywyywyww.wccccw..", ".BBBBBBBBBB.wccskcw.",
    "wwwwwwwwwwwwwwwwwwww", "wwwwwwwwwwwwwwwwwwwy", "KwKKKwwwwwwwwwKKKwwK", "..KgK.........KgK...",
    "..KKK.........KKK...", NULL
};
static Art GAS_TRUCK_ART = {
    "..nn..nn..nn..nn...........", ".nnnnnnnnnnnnnnnn..........", ".nnnnnnnnnnnnnnnn.nnnnn....",
    ".nwwnnwwnnwwnnwwn.nccccn...", ".nnnnnnnnnnnnnnnn.nccskcn..", ".nnnnnnnnnnnnnnnn.nnnnnnnn.",
    "KKKKKKKKKKKKKKKKKKnnnnnnnny", "KKKKKKKKKKKKKKKKKKnnnnnnnnn", "..KKK........KKK....KKK....",
    "..KgK........KgK....KgK....", "..KKK........KKK....KKK....", NULL
};
static Art CYCLIST_A = {
    ".........rrrr..", ".........rsks..", ".yyyyy..rrr....", ".yyyyy.rrrss...", ".yyyyyrrr...ss.",
    ".yyyyy.nnn..K..", "......nn.nnKK..", "..KKK..n..KKKK.", ".K..gKKnKKg..K.", "K...K..k.K...K.",
    ".K..K....K..K..", "..KK......KK...", NULL
};
static Art CYCLIST_B = {
    ".........rrrr..", ".........rsks..", ".yyyyy..rrr....", ".yyyyy.rrrss...", ".yyyyyrrr...ss.",
    ".yyyyy.nn...K..", "......nnn..KK..", "..KKK..nn.KKKK.", ".K..gKKKnKg..K.", "K...K...kK...K.",
    ".K..K....K..K..", "..KK......KK...", NULL
};
static Art MAN_A = {
    "..dddd.", "..dsks.", "..ssss.", ".rrrrr.", "s.rrr.s", "..rrr..", "..nnn..", ".nn.nn.", "nn...n.",
    "k....kk", NULL
};
static Art MAN_B = {
    "..dddd.", "..dsks.", "..ssss.", "..rrr..", ".srrrs.", "..rrr..", "..nnn..", "..nnn..", "...nn..",
    "...kk..", NULL
};
static Art MAN_UP = {
    "s.dddd.s", "s.dsks.s", ".sssss.r", "..rrrrr.", "..rrr..", "..rrr..", "..nnn..", "..n.n..", "..n.n..",
    "..kkkk.", NULL
};
static Art DRILLER = {
    "..yyy.......", ".yyyyy......", "..dskks.....", "..sss..KKK..", ".ooooosKKKgg", ".ooooossK...",
    ".ooooo..K...", "..nnn.......", "..n.n.......", "..n.n.......", "..kkkk......", NULL
};
static Art GRANNY_A = {
    "..ggg....", ".ggggg...", "..gsks.s.", "..sss.s..", ".mmmmm...", "smmmmm...", ".mmmmm...", ".mwmwm...",
    "mmmmmmm..", "..s.s....", "..r.r....", NULL
};
static Art GRANNY_B = {
    "..ggg....", ".ggggg...", "..gsks...", "..ssss...", ".mmmmmss.", "smmmmm...", ".mmmmm...", ".mwmwm...",
    "mmmmmmm..", "..s.s....", "..r.r....", NULL
};
static Art SLIPPER_ART = {"rr...", "nnnnn", NULL};
static Art PARASOL_ART = {
    "......r......", "...rryyrrr...", "..rryyyyrrr..", ".rrryyyyyrrr.", "rrryyyrryyyrr", "......w......",
    "......w......", "......w......", "......w......", "......w......", NULL
};
static Art ROACH_A = {"..bb.....", "bBBbbb.k.", ".bbbbbdk.", ".dbdbd..k", NULL};
static Art ROACH_B = {".........", ".bbbbb.k.", "bBbbbbdk.", ".bdbdbd.k", NULL};
static Art GRILL = {
    "..rB.rB.rB..", "kkkkkkkkkkkk", "k!o!*!o!*!ok", ".kkkkkkkkkk.", "...K....K...", "...K....K...",
    "..K......K..", "..K......K..", NULL
};
static Art COOK = {
    "..wwww..", "..wwww..", "..dsks..", "..ssss..", ".wrrwr..", "swwwwwss", ".wrwwr..", ".wwwwr..", "..n.n...",
    "..n.n...", "..kkkk..", NULL
};
static Art BREAD_A = {
    "...BBBBB...", "..BByBBBB..", ".BBBBBByBB.", "BBkBBBkBBBB", "BBkBBBkBBBB", "BpBBkBBpBBB", ".BBBBBBBBB.",
    "..BBBBBBB..", "...d...d...", "..dd..dd...", NULL
};
static Art BREAD_B = {
    "...BBBBB...", "..BByBBBB..", ".BBBBBByBB.", "BBkBBBkBBBB", "BBkBBBkBBBB", "BpBBkBBpBBB", ".BBBBBBBBB.",
    "..BBBBBBB..", "....d.d....", "....dddd...", NULL
};
static Art SHIRT = {"rr.rr", "rrrrr", ".rrr.", ".rrr.", ".rrr.", NULL};
static Art TROUSERS = {"nnnn", "nnnn", "n..n", "n..n", "n..n", NULL};
static Art ZOMBIE_A = {
    ".d.dd....", ".eeee....", ".ewke....", ".eeee....", "..ee.....", ".KKKKeeee", ".KgKKK...", ".KKKKeeee",
    ".KKgK....", "..nnn....", ".nn.nn...", ".n...e...", "kk...kk..", NULL
};
static Art ZOMBIE_B = {
    "..d.dd...", "..eeee...", "..ewke...", "..eeee...", "..ee.....", ".KKKKeeee", ".KgKKK...", ".KKKKeeee",
    ".KKgK....", "..nnn....", "..nnn....", "..ne.....", "..kkk....", NULL
};
static Art MUG = {"wwww.", "wrwww", "wwww.", NULL};
static Art LADYBIRD_A = {"..rkrr.k.", ".rrkrkrkk", "rkrkrrrkw", "rrrkrkrkk", ".k..k..k.", NULL};
static Art LADYBIRD_B = {"..rkrr.k.", ".rrkrkrkk", "rkrkrrrkw", "rrrkrkrkk", "k..k..k..", NULL};
static Art FROG = {
    ".......eee...", "......ewwke..", "...eeeewkke..", "..eeeeeeeeee.", ".eeeeeeeeeeee", "eeeeeeeyyyyy.",
    "eeEEeeyyyyy..", "eEEEeeeyeee..", ".eeeee..eeee.", NULL
};
static Art FROG_OPEN = {
    ".......eee...", "......ewwke..", "...eeeewkke..", "..eeeeeeeeee.", ".eeeeeerrrrr.", "eeeeeeerrrr..",
    "eeEEeeyyyyyy.", "eEEEeeeyeee..", ".eeeee..eeee.", NULL
};
static Art RUBBER_DUCK = {
    "............yyyyy....", "...........yyyyyyy...", "...........yyyywkyoo.", "...........yyyykkyooo",
    "...........yyyyyyyoo.", "...........yyyyyyy...", "y...........yyyyy....", "yy.......yyyyyyyyy...",
    "yyyyyyyyyyyyyyyyyyy..", "yyyyyBBBBBBByyyyyyy..", "yyyyyyBBBBBByyyyyyy..", ".yyyyyyyyyyyyyyyyyy..",
    "..yyyyyyyyyyyyyyyy...", "....yyyyyyyyyyyy.....", NULL
};
static Art DEPLOY_TRUCK = {
    "wwwwwwwwwwwwwwwwwwwwwwwwwww.......", "wwwwwwwwwwwwwwwwwwwwwwwwwww.nnnnn.",
    "wwwwwwwwwwwwwwwwwwwwwwwwwww.nccccn", "wwwwwwwwwwwwwwwwwwwwwwwwwww.ncwskn",
    "wwwwwwwwwwwwwwwwwwwwwwwwwww.nnnnnn", "wwwwwwwwwwwwwwwwwwwwwwwwwwwKnnnnny",
    "wwwwwwwwwwwwwwwwwwwwwwwwwwwKnnnnnn", "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK",
    "..KKK..KKK.............KKK...KKK..", "..KgK..KgK.............KgK...KgK..",
    "..KKK..KKK.............KKK...KKK..", NULL
};
static Art PULLER = {
    ".ddd.....", ".dsks....", "..sss....", ".eeee....", ".eeeesss.", ".eeeesss.", "..eee....", "..nnn....",
    ".nn.nn...", "nn...nn..", "kk....kk.", NULL
};
static Art PULLING_BOT = {
    "...!.....", ".ggggg...", ".gcgcg...", ".ggggg...", "..KKKKgg.", ".KKKKKgg.", ".KrKKK...", ".KKKKK...",
    "..K..K...", ".K....K..", "kk....kk.", NULL
};
static Art KEYBOARD_ART = {
    "KKKKKKKKKKKKKKKKK", "KwKwKwKwKwKwKwKwK", "KKwKwKwKwKwKwKwKK", "KwKKwwwwwwwwwKKwK", "KKKKKKKKKKKKKKKKK", NULL
};
static Art CAKE = {
    "......wwwwwwwwww......", ".....wpwwpwwpwwpw.....", ".....pppppppppppp.....", ".....pwppwppwppwp.....",
    "..wwwwwwwwwwwwwwwwww..", ".wwpwwpwwpwwpwwpwwpww.", ".bbwbbbwbbbwbbbwbbbwb.", ".bbbbbbbbbbbbbbbbbbbb.",
    ".rbbrbbrbbrbbrbbrbbrb.", "gggggggggggggggggggggg", NULL
};
static Art PARTY_GIRL_A = {
    "..dddd..", ".ddsks..", ".ddsss..", ".dpppp..", ".spppps.", "..ppp...", ".ppppp..", ".pwpwp..", "..s.s...", ".kk.kk..", NULL
};
static Art PARTY_GIRL_B = {
    "..dddd..", ".ddsks..", ".ddsss..", ".dpppp..", ".spppps.", "..ppp...", ".ppppp..", ".pwpwp..", "...s....", "...kk...", NULL
};
static Art PARTY_GIRL_UP = {
    ".sdddds.", ".ddkskds", ".ddsrsd.", ".dppppd.", "..pppp..", "..ppp...", ".ppppp..", ".pwpwp..", "..s.s...", "..k.k...", NULL
};
static Art PARTY_HAT = {"..y..", "..m..", ".mym.", "mmmym", NULL};
static Art PARTY_BALLOON = {".rrr.", "rrwrr", "rrrwr", "rrrrr", ".rrr.", "..r..", NULL};
static Art TRAVELLER_A = {
    "...bbb.....", ".bbbbbbb...", "..dkkkk....", "..dsss.....", "..yryry....", ".syyryy....", ".srryrr....",
    "bbbyyys....", "bbbBBB.....", "bbbB.BB....", ".s..s..s...", ".kk...kk...", NULL
};
static Art TRAVELLER_B = {
    "...bbb.....", ".bbbbbbb...", "..dkkkk....", "..dsss.....", "..yryry....", ".syyryy....", ".srryrr....",
    "bbbyyys....", "bbbBBB.....", "bbbBBB.....", "...ss......", "...kkk.....", NULL
};
static Art TUG_PLANE = {
    "yy.....cc....", "yyy...yccyy..", "yyyyyyyyyyyyk", ".yyyywwwwwyyk", "...yyyyyyyyy.", ".......k.k...", NULL
};

static Art PIG_A = {
    "........p.p..", "p......ppppp.", ".pppppppkpkp.", "pppppppppppmm", "pppppppppppmm", "ppppppppppp..",
    ".pp.p..pp.p..", ".k..k..k..k..", NULL
};
static Art PIG_B = {
    "........p.p..", "p......ppppp.", ".pppppppkpkp.", "pppppppppppmm", "pppppppppppmm", "ppppppppppp..",
    "..ppp...ppp..", "...k.....k...", NULL
};
static Art CORN = {".yy..", "yyyy.", "yyyye", "eyyee", "eeee.", ".ee..", NULL};
static Art BALL = {".ww.", "wkww", "wwkw", ".ww.", NULL};
static Art SHOPPER_A = {
    "..dddd..", "..dsks..", "..ssss..", ".mmmmm..", "smmmmms.", "smmmmms.", "..nnn...", ".nn.nn..", "nn...n..",
    "k....kk.", NULL
};
static Art SHOPPER_B = {
    "..dddd..", "..dsks..", "..ssss..", ".mmmmm..", "smmmmms.", "smmmmms.", "..nnn...", "..nnn...", "...nn...",
    "...kk...", NULL
};
static Art VACUUM_ART = {"..kkkkkkkkk..", ".kKKKKKKKKKk.", "kkkkkkkkkkeekk", ".g..KKKKK..g..", NULL};
static Art PHONE_UP = {
    "......kk", ".ddddsnn", ".dsks.nn", "..ssss..", ".rrrr...", "srrr....", "s.rrr...", "..nnn...", "..n.n...",
    "..n.n...", "..kkkk..", NULL
};
static Art CONE = {"BBBB", ".BB.", ".BB.", NULL};
static Art MOVER_A = {
    "..nnnn.", "..dsks.", "..ssss.", "s.ooo.s", "sooooos", ".ooooo.", "..ooo..", "..KKK..", ".KK.KK.", "KK...K.",
    "k....kk", NULL
};
static Art MOVER_B = {
    "..nnnn.", "..dsks.", "..ssss.", "s.ooo.s", "sooooos", ".ooooo.", "..ooo..", "..KKK..", "..KKK..", "...KK..",
    "...kk..", NULL
};
static Art SOFA_ART = {
    ".rrrrrrrrrrrrrrrrrr.", ".rrrrrrrrrrrrrrrrrr.", "rrrrrrrrrrrrrrrrrrrr", "rrwwwwwwwrrwwwwwwwrr",
    "rrrrrrrrrrrrrrrrrrrr", "rrrrrrrrrrrrrrrrrrrr", ".d................d.", NULL
};

static Art GRASSHOPPER = {
    ".y....y....", "..k..k.....", "..rrrrr....", ".rrsksk....", ".rrssss....", ".rrsrrs....", "..rssss....",
    ".rrrrrrr...", "rrryryrrr..", "r.ryyyr.r..", "s.rryrr.s..", "..yyyyy....", "..yy.yy....", "..rr.rr....",
    "..rr.rr....", ".yyy.yyy...", NULL
};
static Art GRASSHOPPER_UP = {
    ".y....y....", "..k..k.....", "..rrrrr....", ".rrsksk....", ".rrssss..s.", ".rrskks..r.", "..rssss.rr.",
    ".rrrrrrrr..", "rrryryrr...", "r.ryyyr....", "s.rryrr....", "..yyyyy....", "..yy.yy....", "..rr.rr....",
    "..rr.rr....", ".yyy.yyy...", NULL
};
static Art MALLET = {".rryrr.", ".rryrr.", ".rryrr.", "...y...", "...y...", "...y...", NULL};

/* ---- Scenes ---------------------------------------------------------- */

static void run(Canvas *c, long long t, int x, int y, const char *clothes) {
    dressed(c, frame(t, 130, 2) ? MAN_A : MAN_B, x, y + frame(t, 130, 2), clothes);
}

static bool egg_car(Canvas *c, long long t) {
    int x = at(t, 11) - 20, y = footing(c, x, 20);
    stamp(c, EGG_CAR_ART, x, y + (frame(t, 180, 4) == 0));
    for (int i = 0; i < 3; i++)
        if (frame(t, 180, 4) > i) for (int j = -i - 1; j <= i + 1; j++) dot(c, x + 11 + i * 2, y + 11 + j, 'S', 100);
    say(c, t / 2600 % 2 ? "10 REAIS!" : "30 OVOS!", x, y);
    return x - 40 < c->w;
}

/* So hot that nobody needs a stove. */
static bool fried_egg(Canvas *c, long long t) {
    static Art whole = {".ww.", "wwww", "wwwB", "wwBB", ".BB.", NULL};
    static Art left = {"w.w.", "wwwB", ".BB.", NULL}, right = {".w.w", "Bwww", ".BB.", NULL};
    const int spot = larger(12, smaller(c->w * 42 / 100, c->w - 71)), speed = 14;
    const long long fall = (spot + 23) * 1000LL / speed, broke = fall + 520, sizzle = broke + 1300;
    const long long done = sizzle + 2600, here = done + 1500, served = here + 5600;
    const bool wide = spot > 46;
    int foot = footing(c, spot - 3, 23);

    int x = at(t, speed) - 20, y = footing(c, x, 20);
    bool bump = t > fall - 160 && t < fall + 120;
    if (t > fall - 400 && t < served + 1500) box(c, spot - 3, foot, 23, 2, 'K', 100);
    if (x - 50 < c->w) {
        stamp(c, EGG_CAR_ART, x, y + (bump ? 2 : frame(t, 180, 4) == 0));
        /* Not over the one that got away. */
        if (t < fall + 100) say(c, "30 OVOS!", x, y);
        else if (wide && x - 42 > spot + 26) say(c, "29 OVOS!", x, y);
    }
    if (t > fall && t < broke) {
        double f = (double)(t - fall) / (double)(broke - fall);
        turned(c, whole, spot + 6, foot + 2 + (int)lround(10 * (1 - f * f)), false, frame(t, 130, 4));
    }
    /* Spreads over the asphalt, turns white, and gets golden around the edges. */
    if (t >= broke && t < served) {
        double cooked = between(t, broke + 500, done), spread = between(t, broke, broke + 700);
        const int middle = spot + 8, half[] = {9, 9, 7, 4};
        for (int j = 0; j < 4; j++) {
            int reach = slide(3, half[j], spread);
            for (int i = -reach; i <= reach; i++) {
                bool rim = !j || abs(i) == reach || (j == 2 && abs(i) > half[3]);
                dot(c, middle + i, foot + 2 + j, !rim ? 'w' : cooked > 0.5 ? 'B' : 'g', 100);
            }
        }
        box(c, middle - 3, foot + 4, 6, 2, 'y', 100);
        box(c, middle - 2, foot + 6, 4, 1, 'y', 100);
        dot(c, middle - 2, foot + 5, 'w', 100);
        stamp(c, left, spot - 8, footing(c, spot - 8, 4));
        stamp(c, right, spot + 21, footing(c, spot + 21, 4));
        if (t > sizzle) {
            for (int i = 0; i < 3; i++) steam(c, spot + 2 + i * 6, foot + 8 - (i != 1) * 2, 7, t + i * 450);
            for (int i = 0; i < 6; i++) {
                unsigned own = noise((unsigned)(t / 120) * 13u + (unsigned)i);
                dot(c, spot + 1 + (int)(own % 15), foot + 5 + (int)(own / 15 % 4), 'o', 100);
            }
            if (t < here - 1000) plate(c, "TSSSS...", wide ? spot - 45 : spot + 27, 0, 'r', 'w');
        }
    }
    /* Somebody was waiting for lunch. */
    int man = t < served ? smaller(spot - 36 + at(t - here, speed), spot - 12) : spot - 12 + at(t - served, speed);
    int my = footing(c, man, 7);
    bool still = t < served && man == spot - 12;
    if (man > -8) stamp(c, still || frame(t, 200, 2) ? MAN_A : MAN_B, man, my);
    if (still && t < here + 3700) {
        char words[24] = "QUE CALOR!";
        if (c->scene->weather.heat >= 30) snprintf(words, sizeof(words), "%d GRAUS!", c->scene->weather.heat);
        bubble(c, words, spot + 27, 0);
    } else if (still) {
        bubble(c, "FALTA SAL!", spot + 27, 0);
        box(c, man + 7, my + 9 + frame(t, 160, 2), 2, 3, 'g', 100);
        for (int i = 0; i < 5; i++)
            dot(c, man + 9 + (int)(noise((unsigned)(t / 90) + (unsigned)i * 7u) % 10), my + 5 + (int)((t / 70 + i * 3) % 5), 'w', 100);
    } else if (t >= served) {
        box(c, man + 7, my + 5, 9, 1, 'K', 100);
        box(c, man + 8, my + 6, 7, 1, 'w', 100);
        box(c, man + 10, my + 7, 3, 1, 'y', 100);
        say(c, "ALMOÇO GRÁTIS!", man, my);
    }
    return t < served || man - 64 < c->w;
}

static bool gas_truck(Canvas *c, long long t) {
    int x = at(t, 10) - 27, y = footing(c, x, 27);
    stamp(c, GAS_TRUCK_ART, x, y + (frame(t, 220, 4) == 0));
    music(c, x + 3, y + 13, t);
    music(c, x + 19, y + 11, t + 800);
    if (t / 1000 % 6 > 2) say(c, "OLHA O GÁS!", x, y);
    return x - 50 < c->w;
}

static bool delivery(Canvas *c, long long t) {
    int x = at(t, 19) - 15 + wave(t, 2100, 3), y = footing(c, x, 15);
    stamp(c, frame(t, 140, 2) ? CYCLIST_A : CYCLIST_B, x, y);
    int dog = at(t, 19) - 36 + wave(t, 1700, 4), dy = footing(c, dog, 14) + frame(t, 120, 2);
    dressed(c, frame(t, 120, 2) ? DOG_A : DOG_B, dog, dy, "Bgpr");
    if (t / 1000 % 5 < 2) say(c, "AU! AU!", dog, dy);
    else if (t / 1000 % 5 < 4) bubble(c, "É SÓ PIZZA!", x + 17, 0);
    return dog - 48 < c->w;
}

static bool late_bus(Canvas *c, long long t) {
    /* It waits at the stop until the very last second. */
    int stop = c->w / 2 - 10;
    long long arrive = (stop + 30) * 1000LL / 20, leave = arrive + 3300;
    int x = t < arrive ? at(t, 20) - 30 : t < leave ? stop : stop + at(t - leave, 26);
    int y = footing(c, x, 30);
    int sign = stop + 33;
    box(c, sign, ground(c), 1, 9, 'K', 100);
    box(c, sign - 1, ground(c) + 8, 4, 4, 'n', 100);
    dressed(c, BUS_ART, x, y, "rn");
    /* Just about to touch the door. */
    long long own = t - arrive + 1500;
    int reach = stop - 9, man = smaller(reach, at(own, 14) - 8);
    if (own < 0) return true;
    if (t < leave + 300) {
        run(c, t, man, footing(c, man, 7), NULL);
        if (own > 1500) say(c, "ESPERA!", man, footing(c, man, 7));
    } else if (t < leave + 6000) {
        int my = footing(c, man, 7);
        stamp(c, t < leave + 1800 ? MAN_UP : MAN_B, man, my);
        if (t > leave + 1500) say(c, "...", man, my);
        for (int i = 0; i < 4; i++) dot(c, man + 9 + i * 2 + at(t - leave, 1), my + i % 3, 'g', 80 - (int)((t - leave) / 100));
    } else {
        int gone = man - at(t - leave - 6000, 9);
        turned(c, frame(t, 300, 2) ? MAN_A : MAN_B, gone, footing(c, gone, 7), true, 0);
        return gone > -8;
    }
    return true;
}

static bool drill(Canvas *c, long long t) {
    int middle = wing(c), x = middle - 8, base = footing(c, x, 18);
    double show = between(t, 0, 1200) - between(t, 21000, 22200);
    int y = slide(-16, base, show);
    bool on = t > 1800 && t < 20500 && t % 6000 > 1500;
    int shake = on ? frame(t, 55, 2) : 0;
    for (int r = 0; r < 14; r++)
        for (int i = 0; i < 5; i++) dot(c, x + 13 + i, y + r, r % 3 == 2 || (i + r / 3 * 2) % 5 == 4 ? 'w' : 'r', 100);
    stamp(c, DRILLER, x + shake, y);
    if (on)
        for (int i = 0; i < 7; i++) {
            unsigned own = noise((unsigned)i + (unsigned)(t / 80));
            dot(c, x + 10 - (int)(own % 7), y + 6 + (int)(own / 9 % 7) - 2, i % 2 ? 'g' : '*', 100);
        }
    if (t > 1200 && t < 20500) {
        /* Silence. Finally over... or not. */
        if (on) plate(c, "TRRRRRRRR", x + 21 + shake, frame(t, 90, 2), 'r', 'w');
        else plate(c, t < 1800 ? "7H DE SÁBADO" : "ACABOU?", x + 21, 0, 'w', 'k');
    }
    return t < 22200;
}

static bool slipper(Canvas *c, long long t) {
    int x = at(t, 13) - 8, y = footing(c, x, 9), boy = x + 34 + wave(t, 2300, 2), by = footing(c, boy, 7);
    long long throw = t % 3400;
    bool out = throw > 500 && throw < 2900;
    stamp(c, out ? GRANNY_B : GRANNY_A, x, y + frame(t, 170, 2));
    stamp(c, frame(t, 130, 2) ? BOY_A : BOY_B, boy, by + frame(t, 130, 2));
    if (out) {
        double f = (double)(throw - 500) / 2400, far = 4 * f * (1 - f);
        int sx = x + 8 + (int)(far * (boy - x - 8)), sy = y + 7 + (int)(far * 4) + (f > 0.5 ? 4 : 0) * (int)(far > 0.3);
        turned(c, SLIPPER_ART, sx, sy, false, frame(t, 110, 4));
        if (f > 0.42 && f < 0.62) text(c, "!", boy + 2, by + 12, 'r');
    } else {
        stamp(c, SLIPPER_ART, x + 6, y + 9);
    }
    if (t / 1000 % 5 > 2) say(c, "VOLTA AQUI!", x, y);
    return x - 48 < c->w;
}

static bool parasol(Canvas *c, long long t) {
    int x = at(t, 16) - 13, hop = abs(wave(t, 2200, 7)), y = footing(c, x, 13) + hop;
    turned(c, PARASOL_ART, x, y, false, frame(t, 380, 4));
    int man = x - 22 + wave(t, 3000, 5), my = footing(c, man, 7);
    run(c, t, man, my, "rcnydk");
    /* Sand and wind. */
    for (int i = 0; i < 10; i++) {
        unsigned own = noise((unsigned)i + 20u);
        int wx = (int)((own + (unsigned)(t / 18)) % (unsigned)(c->w + 20)) - 10;
        for (int k = 0; k < 4; k++) dot(c, wx - k, 2 + (int)(own / 90 % (unsigned)(c->h - 4)), 'w', 50 - k * 10);
    }
    if (t / 1000 % 4 > 1) say(c, "MEU GUARDA-SOL!", man, my);
    return man - 62 < c->w;
}

static bool roach(Canvas *c, long long t) {
    int swoop = wave(t, 1900, 5) + wave(t, 700, 2);
    int x = at(t, 18) - 9 + wave(t, 1300, 5), y = larger(9, 14 + swoop) + ground(c) * 3 / 4;
    static const char *const clothes[] = {NULL, "remEnb", "rydk"};
    /* Nobody is brave once it flies. */
    for (int i = 0; i < 3; i++) {
        int man = at(t, 18) + 12 + i * 11 + wave(t + i * 700, 1800, 2), my = footing(c, man, 7);
        dressed(c, frame(t + i * 90, 110, 2) ? MAN_UP : MAN_A, man, my + frame(t + i * 90, 110, 2), clothes[i]);
    }
    stamp(c, frame(t, 70, 2) ? ROACH_A : ROACH_B, x, y);
    if (frame(t, 70, 2)) for (int i = 0; i < 4; i++) dot(c, x + 1 - i, y + 4 + i / 2, 'B', 60);
    int top = footing(c, at(t, 18) + 10, 10);
    if (t / 1000 % 5 > 1) bubble(c, "ELA VOA!", at(t, 18) - 34, top);
    return x - 36 < c->w;
}

static bool barbecue(Canvas *c, long long t) {
    int middle = wing(c), x = middle - 11, base = footing(c, x, 22);
    double show = between(t, 0, 1200) - between(t, 22000, 23200);
    int y = slide(-14, base, show);
    fumes(c, x + 17, y + 9, 20, t);
    stamp(c, COOK, x, y + (frame(t, 500, 4) == 0));
    stamp(c, GRILL, x + 9, y);
    dot(c, x + 8, y + 6 + frame(t, 160, 2), 'y', 100);
    dot(c, x + 8, y + 7 + frame(t, 160, 2), 'y', 100);
    /* Somebody with a very keen sense of smell. */
    int px = c->digits->x + 2 * c->digits->scale, py = c->digits->top;
    bool stole = t > 17000;
    if (t > 3000 && !stole) {
        turned(c, PERCHED, px, slide(c->h, py, between(t, 3000, 4500)), true, 0);
        if (t > 6000 && frame(t, 500, 2)) dot(c, px, py + 4, 'c', 100);
    }
    if (stole) {
        double f = between(t, 17000, 18300), g = between(t, 18300, 21000);
        int vx = slide(slide(px, x + 14, f), c->w + 4, g), vy = slide(slide(py, y + 8, f), c->h - 6, g);
        stamp(c, PERCHED, vx, vy + wave(t, 300, 1));
        if (g > 0) box(c, vx + 9, vy + 5, 2, 1, 'r', 100);
    }
    if (t > 1500 && t < 22000)
        plate(c, t < 6000 ? "JÁ TÁ SAINDO" : t < 18300 ? "MAIS 5 MINUTOS" : "EI! A PICANHA!", x + 23, 0, 'w', 'r');
    return t < 23200;
}

static bool cheese_bread(Canvas *c, long long t) {
    int x = at(t, 11) - 11;
    for (int i = 0; i < 3; i++) {
        int bx = x - i * 14, y = footing(c, bx, 11), pace = frame(t + i * 130, 240, 2);
        stamp(c, pace ? BREAD_A : BREAD_B, bx, y + pace);
        for (int k = 0; k < 2; k++) steam(c, bx + 3 + k * 4, y + 11, 5, t + k * 500 + i * 300);
    }
    if (t / 1000 % 6 > 1) say(c, t / 6000 % 2 ? "CADÊ O CAFÉ?" : "QUENTINHO!", x - 28, footing(c, x - 40, 10));
    return x - 84 < c->w;
}

static bool clothesline(Canvas *c, long long t) {
    /* Everything was almost dry. */
    double show = between(t, 0, 1000) - between(t, 15500, 16500);
    int left = larger(6, c->w / 6), width = 62, base = slide(-14, ground(c), show);
    int man = t < 3000 ? -10 : at(t - 3000, 9) + left - 30;
    if (t > 1800) drizzle(c, t, 70);
    box(c, left, base, 1, 12, 'b', 100);
    box(c, left + width, base, 1, 12, 'b', 100);
    static const char *const colors[] = {"rr", "rw", "ry", "re", "rm"};
    for (int i = 0; i < 7; i++) {
        int x = left + 4 + i * 8, sway = wave(t + i * 200, 1500, 1);
        if (man + 8 > x) continue;
        dressed(c, i % 3 == 2 ? TROUSERS : SHIRT, x + (sway > 0), base + 5, i % 3 == 2 ? NULL : colors[i % 5]);
    }
    box(c, left, base + 10, width, 1, 'w', 100);
    if (t > 3000) {
        int my = footing(c, man, 7), held = smaller(6, larger(0, (man - left + 4) / 8));
        run(c, t, man, my, "ro");
        for (int i = 0; i < held; i++) box(c, man + 1 - i / 3, my + 4 + i, 6, 1, "rwnyem"[i], 100);
        if (t < 6500 || man > left + width) say(c, "A ROUPA!", man, my);
        return man - 38 < c->w;
    }
    return true;
}

static bool monday(Canvas *c, long long t) {
    /* Shuffles forward only half of the time. */
    long long step = t % 1400, walked = t / 1400 * 700 + smaller((int)step, 700);
    int x = at(walked, 15) - 12, y = footing(c, x, 9);
    stamp(c, step < 700 ? ZOMBIE_A : ZOMBIE_B, x, y);
    stamp(c, MUG, x + 9, y + 6);
    steam(c, x + 11, y + 9, 4, t);
    if (t / 1000 % 8 > 2) say(c, t / 8000 % 2 ? "É SEGUNDA..." : "CAFÉÉÉ...", x, y);
    return x - 54 < c->w;
}

static bool bug(Canvas *c, long long t) {
    int frog = c->w * 3 / 5, fy = footing(c, frog, 13), prey = frog - 26;
    long long arrive = (prey + 9) * 1000LL / 8;
    double tongue = between(t, arrive, arrive + 250) - between(t, arrive + 400, arrive + 800);
    bool caught = t > arrive + 330;
    int x = t < arrive ? at(t, 8) - 9 : caught ? slide(frog, prey, tongue) : prey, y = footing(c, x, 9);
    if (t < arrive + 780) stamp(c, frame(t, 170, 2) ? LADYBIRD_A : LADYBIRD_B, x, caught ? y + 2 : y);
    if (t < arrive && t / 1000 % 5 < 3) say(c, "SOU UM BUG", x, y);
    int hop = t > arrive + 5000 ? at(t - arrive - 5000, 14) : 0, up = hop ? abs(wave(t, 1000, 6)) : 0;
    /* It faces the bug, then hops away. */
    turned(c, tongue > 0 ? FROG_OPEN : FROG, frog + hop, hop ? footing(c, frog + hop, 13) + up : fy, !hop, 0);
    if (tongue > 0) for (int i = frog - (int)(tongue * 18); i < frog + 4; i++) dot(c, i, fy + 4, 'p', 100);
    if (t > arrive + 1200 && t < arrive + 4800) plate(c, "CORRIGIDO!", frog - 46, 0, 'E', 'w');
    return frog + hop < c->w;
}

static bool duck(Canvas *c, long long t) {
    int x = at(t, 8) - 21, y = footing(c, x, 21) + abs(wave(t, 1500, 1));
    stamp(c, RUBBER_DUCK, x, y);
    static const char *const words[] = {"QUACK?", "EXPLICA DE NOVO", "E SE FOR CACHE?"};
    if (t / 1000 % 5 > 0) say(c, words[t / 5000 % 3], x, y);
    return x - 66 < c->w;
}

static bool deploy(Canvas *c, long long t) {
    int x = at(t, 12) - 34, y = footing(c, x, 34);
    fumes(c, x + 8, y + 15, 26, t);
    flame(c, x + 1, y + 11, 25, 8, t);
    stamp(c, DEPLOY_TRUCK, x, y + (frame(t, 160, 3) == 0));
    text(c, "DEPLOY", x + 2, y + 5 + (frame(t, 160, 3) == 0), 'r');
    if (t / 1000 % 6 > 1) say(c, t / 6000 % 2 ? "É SEXTA!" : "TÁ TUDO BEM", x, y);
    return x - 52 < c->w;
}

static bool keyboard(Canvas *c, long long t) {
    double show = between(t, 0, 1200) - between(t, 20500, 21700);
    int middle = larger(24, c->w / 4), y = slide(-14, ground(c), show);
    bool truce = t > 15000;
    int tug = truce ? 0 : wave(t, 2600, 5) + wave(t, 700, 1);
    int x = middle - 8 + tug;
    stamp(c, KEYBOARD_ART, x, y + 4);
    stamp(c, PULLER, x - 8, y);
    turned(c, PULLING_BOT, x + 16, y, true, 0);
    if (!truce)
        for (int i = 0; i < 6; i++) {
            /* Keys do not survive this. */
            long long own = t + i * 370;
            int age = (int)(own % 1500) / 60;
            unsigned id = noise((unsigned)(own / 1500) * 7u + (unsigned)i);
            dot(c, x + (int)(id % 17), y + 9 + age - age * age / 12, 'w', 100);
        }
    if (t > 1200 && t < 20500)
        plate(c, truce ? "COMMIT JUNTOS!" : t / 1800 % 2 ? "É MEU!" : "BIP! MEU!", middle + 24, 0, truce ? 'E' : 'w', truce ? 'w' : 'k');
    if (truce) confetti(c, t - 15000, middle - 24, 48, 24);
    return t < 21700;
}

/* A tease between friends. The pig has its own opinion about 1951. */
static bool mundial(Canvas *c, long long t) {
    const char *s = "O PALMEIRAS NÃO TEM MUNDIAL";
    c->mirror = true;
    int w = text_width(s) + 6, x = at(t, 17) - 13, y = c->h - 9, left = x - 5 - w;
    dressed(c, TUG_PLANE, x, y + 1, "ye");
    dot(c, x + 13, y + (frame(t, 60, 2) ? 2 : 5), 'K', 100);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 3 : 4), 'K', 100);
    for (int i = 1; i < 6; i++) dot(c, x - i, y + 4, 'K', 100);
    box(c, left, y, w, 9, 'w', 100);
    text(c, s, left + 3, y + 1, 'E');
    for (int j = 0; j < 9; j++)
        for (int i = 1; i <= 4; i++)
            if (abs(j - 4) >= i - frame(t, 200, 2)) dot(c, left - i, y + j, 'E', 100);
    int pig = at(t - 2500, 13) - 13, py = footing(c, pig, 13), hop = abs(wave(t, 700, 2));
    if (t > 2500) {
        stamp(c, frame(t, 150, 2) ? PIG_A : PIG_B, pig, py + hop);
        for (int i = 0; i < 2; i++) box(c, pig + 3 + i * 3, py + hop + 2, 1, 3, 'e', 100);
        if (t / 1000 % 6 > 1) say(c, t / 6000 % 2 ? "TEM SIM!" : "E 1951?!", pig, py);
    }
    return left - 5 < c->w || pig - 40 < c->w;
}

static bool pamonha(Canvas *c, long long t) {
    int x = at(t, 11) - 20, y = footing(c, x, 20);
    dressed(c, EGG_CAR_ART, x, y + (frame(t, 180, 4) == 0), "wewyye");
    for (int i = 0; i < 2; i++) stamp(c, CORN, x + 1 + i * 5, y + 9);
    steam(c, x + 3, y + 15, 5, t);
    steam(c, x + 8, y + 15, 5, t + 600);
    static const char *const cries[] = {"PAMONHA!", "PAMONHA!", "PAMONHA!", "É O PURO CREME!"};
    say(c, cries[t / 1700 % 4], x, y);
    return x - 66 < c->w;
}

static bool football(Canvas *c, long long t) {
    /* Off the digits, twice, and then into somebody's window. */
    const Digits *d = c->digits;
    int kid = larger(4, c->w / 8), y = footing(c, kid, 7), far = c->w - 16, top = d->top;
    static const char *const shirts[] = {NULL, "rydk"};
    for (int i = 0; i < 2; i++) {
        int away = t > 9200 ? at(t - 9200, 26) : 0, x = kid - i * 9 - away;
        if (away) turned(c, frame(t, 110, 2) ? MAN_A : MAN_B, x, footing(c, x, 7) + frame(t, 110, 2), true, 0);
        else dressed(c, t > 1000 && t < 1500 && !i ? MAN_A : t > 6600 ? MAN_UP : MAN_B, x, footing(c, x, 7), shirts[i]);
    }
    /* The house on the other side. */
    int house = footing(c, far, 14);
    box(c, far, house, 14, 12, 'B', 100);
    for (int i = 0; i < 7; i++) box(c, far - 1 + i, house + 12 + i, 16 - 2 * i, 1, 'r', 100);
    box(c, far + 4, house + 4, 6, 5, t > 6500 ? 'k' : 'c', 100);
    if (t > 6500) for (int i = 0; i < 6; i++) dot(c, far + 4 + (int)(noise((unsigned)i) % 6), house + 4 + i * 5 / 6, 'c', 100);
    static const int hits[][2] = {{0, 0}, {30, 1}, {68, 1}, {100, 0}};
    if (t > 1200 && t < 6500) {
        int leg = smaller(2, (int)((t - 1200) / 1767));
        double f = (double)(t - 1200 - leg * 1767) / 1767;
        int from = kid + 8, reach = far + 4 - from;
        int ax = from + reach * hits[leg][0] / 100, bx = from + reach * hits[leg + 1][0] / 100;
        int ay = leg ? top : y + 1, by = leg < 2 ? top : house + 5;
        int arc = (int)(4 * f * (1 - f) * smaller(14, larger(6, c->h - top)));
        turned(c, BALL, slide(ax, bx, 0) + (int)((bx - ax) * f), ay + (int)((by - ay) * f) + arc, false, frame(t, 120, 4));
    }
    if (t < 1100) bubble(c, "CHUTA!", kid + 10, 0);
    if (t > 6500 && t < 8800) plate(c, "CRASH!", far - 32, 0, 'r', 'w');
    if (t > 7300 && t < 9200) bubble(c, "FOI ELE!", kid + 10, 0);
    if (t > 9600) {
        const char *s = t < 12500 ? "QUEM FOI?!" : "DEVOLVO NÃO!";
        plate(c, s, far - 6 - text_width(s), 0, 'w', 'r');
    }
    return t < 15500;
}

static bool shopping(Canvas *c, long long t) {
    int x = at(t, 9) - 12, y = footing(c, x, 8), sway = wave(t, 1900, 1.4);
    /* Two trips are for the weak. */
    for (int i = 0; i < 3; i++) {
        box(c, x - 5 + i * 2 - i / 2, y + 1 + i % 2, 4, 5, "wyc"[i], 100);
        box(c, x + 6 + i * 2, y + 1 + (i + 1) % 2, 4, 5, "cwo"[i], 100);
    }
    stamp(c, frame(t, 260, 2) ? SHOPPER_A : SHOPPER_B, x, y);
    for (int i = 0; i < 5; i++) box(c, x + 1 + sway * i / 3, y + 10 + i * 3, 6, 3, "oewny"[i], 100);
    /* One orange never makes it home. */
    long long drop = t % 4200;
    if (drop > 1800) {
        int age = (int)(drop - 1800) / 60, ox = x - 2 - age / 3;
        box(c, ox, larger(footing(c, ox, 3), y + 20 - age), 2, 2, 'o', 100);
    }
    if (t / 1000 % 6 > 1) say(c, t / 6000 % 2 ? "NÃO PRECISA AJUDA" : "UMA VIAGEM SÓ!", x - 5, y);
    return x - 78 < c->w;
}

static bool vacuum(Canvas *c, long long t) {
    /* Bumps into nothing, turns around, and carries on. */
    long long lap = t % 5200;
    int back = lap < 3600 ? 0 : (int)(lap - 3600) * 6 / 1000;
    int x = (int)(t / 5200) * 41 + (int)(smaller((int)lap, 3600) * 14 / 1000) - back - 14, y = footing(c, x, 14);
    stamp(c, VACUUM_ART, x, y);
    dot(c, x + 6, y + 3, frame(t, 400, 2) ? 'e' : '!', 100);
    stamp(c, CAT_SLEEP, x + 1, y + 4);
    for (int i = 0; i < 4; i++) dot(c, x + 16 + i * 2 - (int)(t / 120 % 3), y + i % 2, 'g', 80 - i * 15);
    if (lap > 3300 && lap < 4300) text(c, "!", x + 15, y + 6, 'r');
    if (t / 1000 % 7 > 3) say(c, t / 7000 % 2 ? "MAIS RÁPIDO" : "MEU UBER", x, y);
    return x - 50 < c->w;
}

static bool signal_hunt(Canvas *c, long long t) {
    int x = at(t, 9) - 8, y = footing(c, x, 8);
    int bars = "0112003410"[t / 900 % 10] - '0';
    stamp(c, PHONE_UP, x, y + (bars < 4 && frame(t, 260, 2)));
    for (int i = 0; i < 4; i++) box(c, x + 10 + i * 2, y + 9, 1, 1 + i, i < bars ? 'e' : 'K', 100);
    say(c, bars == 4 ? "NÃO RESPIRA!" : bars ? "PERAÍ..." : "ALÔ? ALÔ?", x, y);
    return x - 54 < c->w;
}

static bool jogger(Canvas *c, long long t) {
    int x = at(t, 10) - 8, y = footing(c, x, 7);
    dressed(c, frame(t, 200, 2) ? MAN_A : MAN_B, x, y + frame(t, 200, 2), "rynk");
    box(c, x + 2, y + 8 + frame(t, 200, 2) + 1, 4, 1, 'r', 100);
    for (int i = 0; i < 3; i++) dot(c, x - 1 - i, y + 7 + (int)((t / 120 + i * 2) % 4), 'c', 100);
    /* Overtaken by someone in slippers. */
    long long own = t - 4500;
    int gran = at(own, 21) - 10;
    if (own > 0 && gran < c->w + 40) {
        int gy = footing(c, gran, 9);
        stamp(c, frame(t, 120, 2) ? GRANNY_A : GRANNY_B, gran, gy + 1 + frame(t, 120, 2));
        if (gran > x + 12) bubble(c, "BOM DIA!", gran - 40, larger(0, smaller(gy, 5)));
    }
    if (own < 1500 || gran > x + 62) say(c, t < 6000 ? "SÓ MAIS 1 KM" : "SEGUNDA EU VOLTO", x, y);
    return x - 74 < c->w;
}

static bool ice_cream(Canvas *c, long long t) {
    int stop = c->w * 2 / 5;
    long long arrive = (stop + 8) * 1000LL / 11, eaten = arrive + 4500;
    int x = smaller(stop, at(t, 11) - 8), y = footing(c, x, 7);
    bool dropped = t > arrive + 400;
    stamp(c, dropped ? BOY_B : frame(t, 240, 2) ? BOY_A : BOY_B, x, y);
    int scoop = x + 8, ground = footing(c, stop + 8, 5);
    stamp(c, CONE, scoop, y + 8);
    if (!dropped) {
        box(c, scoop, y + 11, 4, 1, 'p', 100);
        box(c, scoop + 1, y + 12, 2, 1, 'p', 100);
    } else {
        int fall = larger(ground, y + 11 - (int)((t - arrive - 400) / 50));
        if (t < eaten) box(c, scoop + 4, fall, 4, 2, 'p', 100);
    }
    /* Every tragedy is somebody's lucky day. */
    int dog = t < arrive + 1500 ? c->w + 2 : larger(stop + 13, c->w + 2 - at(t - arrive - 1500, 34));
    if (t > eaten + 3500) dog += at(t - eaten - 3500, 26);
    if (t > arrive + 1500)
        turned(c, frame(t, 140, 2) ? DOG_A : DOG_B, dog, footing(c, dog, 14), t < eaten + 3500, 0);
    if (dropped && t < eaten) say(c, t < arrive + 1700 ? "NÃÃÃO!" : "...", x, y);
    if (t > eaten && t < eaten + 3500) bubble(c, "DE NADA!", dog + 16, 0);
    return t < eaten + 3500 || dog < c->w;
}

static bool mosquito(Canvas *c, long long t) {
    double show = between(t, 0, 900) - between(t, 19500, 20500);
    int middle = wing(c), x = middle - 4, base = footing(c, x, 7), y = slide(-12, base, show);
    long long lap = t % 3800;
    bool clap = lap > 2900 && t < 18000, awake = lap > 1200;
    int mx = x + 4 + wave(t, 1700, 10) + wave(t, 430, 2), my = y + 13 + wave(t, 1100, 3);
    dressed(c, awake ? MAN_UP : MAN_B, x, y, "rwnc");
    if (clap && lap < 3300) text(c, "!", x + 3, y + 12, 'y');
    if (t < 19000) {
        /* It always survives. */
        dot(c, mx, my, 'S', 100);
        dot(c, mx + 1, my, 'S', 100);
        dot(c, mx - 1, my + frame(t, 60, 2), 'w', 80);
        dot(c, mx + 1, my + 1, 'w', frame(t, 60, 2) ? 80 : 30);
        dot(c, mx + 2, my - 1, 'S', 100);
    }
    if (t > 900 && t < 19500)
        plate(c, t > 18000 ? "PERDI O SONO" : clap ? "PLAFT!" : awake ? "CADÊ?!" : "BZZZZZZ", x + 18, 0, clap ? 'r' : 'w', clap ? 'w' : 'k');
    return t < 20500;
}

static bool sofa(Canvas *c, long long t) {
    long long lap = t % 5000, walked = t / 5000 * 3200 + smaller((int)lap, 3200);
    bool stuck = lap > 3200;
    int x = at(walked, 13) - 34, y = footing(c, x, 34);
    int tilt = stuck ? wave(t, 700, 2) : 0, pace = !stuck && frame(t, 260, 2);
    stamp(c, pace ? MOVER_A : MOVER_B, x, y);
    dressed(c, pace ? MOVER_B : MOVER_A, x + 26, y, "oe");
    stamp(c, SOFA_ART, x + 6, y + 6 + tilt);
    if (stuck) say(c, t / 5000 % 3 == 0 ? "VIRA! VIRA!" : t / 5000 % 3 == 1 ? "PRA ESQUERDA!" : "A OUTRA!", x, y);
    else if (t / 5000 % 2) say(c, "CUIDADO O DEDO", x, y);
    return x - 60 < c->w;
}

static bool queue_line(Canvas *c, long long t) {
    /* The line moves in fits, and one of them has just a question. */
    long long lap = t % 2200, walked = t / 2200 * 1100 + smaller((int)lap, 1100);
    int x = at(walked, 17) - 8;
    static const char *const clothes[] = {"re", "ryddnk", NULL, "rnnK", "rmdynd", "rw"};
    bool walking = lap < 1100;
    for (int i = 0; i < 6; i++) {
        int px = x - i * 9, y = footing(c, px, 7);
        dressed(c, walking && frame(t + i * 90, 220, 2) ? MAN_A : MAN_B, px, y, clothes[i]);
    }
    static const char *const words[] = {"É RAPIDINHO", "SÓ UMA PERGUNTA", "É AQUI O FIM?", "TÔ COM ELA"};
    if (t / 1000 % 5 > 0) say(c, words[t / 5000 % 4], x - 45, footing(c, x - 50, 7));
    return x - 118 < c->w;
}

/* Copies the next line of a speech, as many words as fit in width letters,
 * and returns what is left. A bar forces a pause. */
static const char *next_line(const char *s, int width, char *out, size_t size) {
    size_t used = 0, last = 0, i = 0;
    int letters = 0;
    for (; s[i] && s[i] != '|'; i++) {
        if (s[i] == ' ') last = i;
        if (((unsigned char)s[i] & 0xc0) != 0x80 && ++letters > width && last) { i = last; break; }
    }
    used = i < size ? i : size - 1;
    snprintf(out, size, "%.*s", (int)used, s);
    s += i;
    while (*s == ' ' || *s == '|') s++;
    return s;
}

/* A tribute to the hero whose proverbs never came out right. */
static bool chapolin(Canvas *c, long long t) {
    static const char *const sayings[] = {
        "QUEM RI POR ÚLTIMO COME MAIS CHOCOLATE|NÃO...|O QUE TEM MAIS SALIVA RI MELHOR",
        "NÃO HÁ PIOR SURDO DO QUE AQUELE QUE NÃO OUVE NADA!",
        "MAIS VALE PREVENIR DO QUE DOIS VOANDO!|ESPERA...|MAIS VALE UM PÁSSARO NA MÃO DO QUE REMEDIAR",
        "PAU QUE NASCE TORTO E TE DIREI QUEM ÉS!",
        "CRIE UMA COBRA E TE DIREI QUEM ÉS|NÃO...|DIGA-ME COM QUEM ANDAS E MORRERÁ PICADO",
        "EM CASA DE PEIXE NA REDE O ESPETO É DO FERREIRO",
        "QUEM SE ARRISCA NÃO ENTRA MOSCA!|NÃO É ISSO...|EM BOCA FECHADA SE VAI A ROMA",
        "AMIGOS, AMIGOS, TANTO FURA ATÉ QUE BATE",
        "FAZER ALGUÉM SEM OLHAR O BEM QUE TEM|NÃO...|FAZER O BEM SEM OLHAR O QUE TEM ALGUÉM",
        "NÃO HÁ NADA NOVO QUE DURE CEM ANOS",
        "O PERIGO MORREU DE VELHO|NÃO, NÃO...|O SEGURO MORREU DE PERIGO PORQUE ESTAVA VELHO",
        "QUEM MUITO CORRE NUNCA CHEGA",
        "DOIS OLHOS VEEM MAIS QUE UM CORAÇÃO QUE NÃO SENTE|NÃO...|OLHOS QUE NÃO VEEM NÃO DEVERIAM SE METER EM PROCURAR",
        "EM RIO DE PIRANHAS NÃO FAÇO O QUE FAÇA",
        "EM MOSCA FECHADA NÃO ENTRAM BOCAS!|EM BOCA FECHADA DO QUE ACOMPANHADO",
        "GATO ESCALDADO, MOSTRA A COBRA",
        "POUCO FAZ QUEM AJUDA ATRAPALHANDO",
        "O ERRO COMETE-SE AO EQUIVOCAR-SE",
        "MAIS VALE MOSTRAR O PAU, DO QUE UM NA MÃO",
        "QUEM NÃO TEM CÃO, TANTO BATE ATÉ QUE FURA",
        "OS GATOS FAZEM A FESTA QUANDO O CÃO VAI CAÇAR O RATO",
        "MAIS VALE UM ARREPENDIMENTO AGORA, DO QUE DOIS PASSARINHOS LÁ FORA!",
        "PALMA, PALMA!|NÃO PRIEMOS CÂNICO!"
    };
    unsigned pick = c->turn % (unsigned)COUNT(sayings);
    bool calm = pick == (unsigned)COUNT(sayings) - 1;
    char speech[400], line[80] = "";
    snprintf(speech, sizeof(speech), calm ? "%s" : "JÁ DIZ O VELHO E CONHECIDO DITADO...|%s|BOM, A IDEIA É ESSA!", sayings[pick]);

    int middle = wing(c), x = middle - 5, base = footing(c, x, 9), start = x + 19;
    int width = larger(10, smaller(30, (c->w - start - 6) / 4));
    const long long landing = 900, first = 1800;
    long long own = t - first, spoken = 0;
    const char *rest = speech;
    bool talking = false;
    while (*rest) {
        char now[80];
        rest = next_line(rest, width, now, sizeof(now));
        long long length = 1100 + 65LL * text_width(now) / 4;
        if (own >= spoken && own < spoken + length) {
            talking = true;
            snprintf(line, sizeof(line), "%s", now);
        }
        spoken += length;
    }
    /* Drops in, and jumps out as soon as he gives up. */
    long long out = t - first - spoken;
    int y = t < landing ? slide(c->h, base, (double)(t * t) / (double)(landing * landing)) :
            out > 0 ? base + (int)(out * out / 14000) : base;
    if (t >= landing && t < landing + 500)
        for (int i = -7; i <= 7; i++) dot(c, x + 4 + i + (int)(i * (t - landing) / 160), base + abs(i) % 2, 'g', 80);
    bool gesture = talking ? frame(t, 450, 2) : out > 0;
    stamp(c, gesture ? GRASSHOPPER_UP : GRASSHOPPER, x, y);
    if (gesture) stamp(c, MALLET, x + 6, y + 11);
    else stamp(c, MALLET, x + 7, y + 4);
    if (talking) {
        plate(c, line, start, 0, 'w', 'r');
        dot(c, start - 1, 3, 'w', 100);
    }
    return y < c->h + 2 || out <= 0;
}

/* "São 16h de uma quarta-feira, semana praticamente encerrada." */
static bool wednesday(Canvas *c, long long t) {
    const char *s = "SÃO 16H DE UMA QUARTA-FEIRA, SEMANA PRATICAMENTE ENCERRADA";
    /* Always leftwards, so that the sentence starts from its beginning. */
    c->mirror = true;
    int w = text_width(s) + 6, x = at(t, 21) - 13, y = c->h - 9, left = x - 5 - w;
    int man = at(t, 13) - 40, my = footing(c, man, 9);
    stamp(c, frame(t, 260, 2) ? TRAVELLER_A : TRAVELLER_B, man, my);
    if (man > c->w / 4 && t / 1000 % 5 > 1) say(c, "FUI!", man, my);
    stamp(c, TUG_PLANE, x, y + 1);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 2 : 5), 'K', 100);
    dot(c, x + 13, y + (frame(t, 60, 2) ? 3 : 4), 'K', 100);
    for (int i = 1; i < 6; i++) dot(c, x - i, y + 4, 'K', 100);
    box(c, left, y, w, 9, 'w', 100);
    text(c, s, left + 3, y + 1, 'n');
    for (int j = 0; j < 9; j++)
        for (int i = 1; i <= 4; i++)
            if (abs(j - 4) >= i - frame(t, 200, 2)) dot(c, left - i, y + j, 'n', 100);
    return left - 5 < c->w || man - 24 < c->w;
}

static bool birthday(Canvas *c, long long t) {
    double show = between(t, 0, 1500) - between(t, 25500, 27000);
    char words[80];
    snprintf(words, sizeof(words), *c->name ? "PARABÉNS, %s!" : "PARABÉNS!", c->name);
    if (text_width(words) + 34 > c->w) snprintf(words, sizeof(words), "PARABÉNS!");
    int total = 26 + text_width(words) + 4, x = larger(2, (c->w - total) / 2), y = slide(-16, ground(c), show);
    bool blown = t > 17000;
    for (int i = 0; i < 10; i++) {
        long long own = t - 800 - i * 1300;
        unsigned id = noise((unsigned)i + 30u);
        int side = larger(14, c->scene->side), bx = 1 + (int)(id % (unsigned)(side - 6)), by = at(own, 5) - 12;
        if (i & 1) bx = c->w - 6 - bx;
        if (own < 0) continue;
        bx += wave(own, 3100, 2);
        for (int k = 1; k < 6; k++) dot(c, bx + 2 + wave(own + k * 160, 1300, 1), by - k, 'w', 80);
        static const char *const colors[] = {"rr", "ry", "rn", "rm", "re", "ro"};
        dressed(c, PARTY_BALLOON, bx, by, colors[i % 6]);
    }
    stamp(c, CAKE, x, y);
    for (int i = 0; i < 4; i++) {
        int cx = x + 7 + i * 3;
        box(c, cx, y + 10, 1, 3, "cyer"[i], 100);
        if (!blown) {
            dot(c, cx, y + 13, 'o', 100);
            dot(c, cx + (frame(t + i * 170, 260, 3) == 0), y + 14, '*', 100);
        } else if (t < 20000) {
            steam(c, cx, y + 13, 4, t + i * 200);
        }
    }
    if (t > 1500 && t < 25500) plate(c, words, x + 26, ground(c) + abs(wave(t, 1200, 1)), blown ? 'm' : 'w', blown ? 'w' : 'm');
    if (t > 13500 && t < 17000) bubble(c, "FAÇA UM PEDIDO", smaller(x, 6), y + (ground(c) ? 6 : 17));
    if (blown) confetti(c, t - 17000, 0, c->w, 70);
    return t < 27000;
}

/* Friends inside the presents, and someone who suspects nothing. */
static void present(Canvas *c, int x, int y, int w, int h, const char *colors, double open) {
    if (h <= 0) return;
    box(c, x, y, w, h, colors[0], 100);
    box(c, x + w / 2 - 1, y, 2, h, colors[1], 100);
    int lid = y + h + (int)(open * 45);
    if (open >= 1) return;
    box(c, x - 1, lid, w + 2, 2, colors[0], 100);
    box(c, x + w / 2 - 1, lid, 2, 2, colors[1], 100);
    box(c, x + w / 2 - 3, lid + 2, 2, 2, colors[1], 100);
    box(c, x + w / 2 + 1, lid + 2, 2, 2, colors[1], 100);
}

static bool surprise(Canvas *c, long long t) {
    char words[80];
    snprintf(words, sizeof(words), *c->name ? "VIVA %s!" : "PARABÉNS!", c->name);
    bool beside = text_width(words) + 86 < c->w;
    int x = larger(2, (c->w - 77 - (beside ? text_width(words) + 8 : 0)) / 2), stop = x + 25;
    const long long there = (stop + 8) * 1000LL / 14 + 3500, boo = there + 2600, wish = boo + 9000;
    const long long blow = wish + 3200, end = blow + 10000;
    int y = slide(-20, ground(c), between(t, 0, 1200) - between(t, end - 1200, end));
    double open = between(t, boo, boo + 500);
    bool party = t > boo;

    if (party)
        for (int i = 0; i < 10; i++) {
            long long own = t - boo - i * 500;
            if (own < 0) continue;
            int side = larger(14, c->scene->side), bx = 1 + (int)(noise((unsigned)i + 30u) % (unsigned)(side - 6));
            if (i & 1) bx = c->w - 6 - bx;
            int by = at(own, 6) - 12;
            bx += wave(own, 3100, 2);
            for (int k = 1; k < 6; k++) dot(c, bx + 2 + wave(own + k * 160, 1300, 1), by - k, 'w', 80);
            static const char *const colors[] = {"rr", "ry", "rn", "rm", "re", "ro"};
            dressed(c, PARTY_BALLOON, bx, by, colors[i % 6]);
        }

    /* Whoever hides here cannot resist a peek. */
    static const struct { int x; const char *box, *swap; } friends[] = {
        {0, "ry", "re"}, {12, "ny", "BB"}, {54, "ew", "bb"}, {66, "or", "rndk"}
    };
    for (int i = 0; i < 4; i++) {
        int fx = x + friends[i].x, high = 9, hop = party ? 2 + abs(wave(t + i * 170, 700, 3)) : 0;
        bool animal = i == 1 || i == 2;
        if (party) {
            int fy = y + slide(-2, animal ? 3 : 1, open) + hop;
            if (animal) stamp(c, i == 1 ? DOG_A : CAPYBARA_A, fx - 2, fy);
            else dressed(c, MAN_UP, fx + 1, fy, friends[i].swap);
            stamp(c, PARTY_HAT, fx + (animal ? 6 + (i == 1) : 2), fy + (animal ? 8 : 10));
        }
        present(c, fx, y, 10, high, friends[i].box, open);
        if (!party && t > 1200 && (t / 1300 + i) % 3) {
            box(c, fx + 1, y + high - 3, 8, 2, 'k', 100);
            if ((t + i * 400) % 1700 > 160) {
                int look = t > there - 2500 ? 0 : 1;
                box(c, fx + 2, y + high - 3, 2, 2, 'w', 100);
                box(c, fx + 6, y + high - 3, 2, 2, 'w', 100);
                dot(c, fx + 3 - look, y + high - 3, 'k', 100);
                dot(c, fx + 7 - look, y + high - 3, 'k', 100);
            }
        }
    }

    /* The cake was in the biggest one. */
    int cake = x + 31;
    if (party) {
        stamp(c, CAKE, cake, y);
        for (int i = 0; i < 4; i++) {
            int cx = cake + 7 + i * 3;
            box(c, cx, y + 10, 1, 3, "cyer"[i], 100);
            if (t < blow) {
                dot(c, cx, y + 13, 'o', 100);
                dot(c, cx + (frame(t + i * 170, 260, 3) == 0), y + 14, '*', 100);
            } else if (t < blow + 2500) steam(c, cx, y + 13, 4, t + i * 200);
        }
    }
    if (open < 1) present(c, cake, y, 22, slide(15, 0, open), "mp", open);

    int gx = t < 3500 ? -20 : smaller(at(t - 3500, 14) - 8, stop - 2);
    if (t < there) {
        stamp(c, frame(t, 220, 2) ? PARTY_GIRL_A : PARTY_GIRL_B, gx, larger(y, footing(c, gx, 8)));
    } else {
        bool cheer = party && (t < wish || t > blow + 600);
        int hop = party && t < boo + 700 ? (int)(6 * sin((double)(t - boo) * 3.14159 / 700)) : cheer ? abs(wave(t, 600, 2)) : 0;
        stamp(c, cheer ? PARTY_GIRL_UP : PARTY_GIRL_A, gx, y + hop);
        if (party) stamp(c, PARTY_HAT, gx + 1, y + 10 + hop);
        if (t > wish + 2600 && t < blow + 300)
            for (int i = 0; i < 5; i++) dot(c, gx + 8 + i + frame(t, 90, 3), y + 8 + i, 'w', 80);
    }
    if (t > 1500 && t < 3600) bubble(c, "SHHH...", x + 80 < c->w - 40 ? x + 80 : x + 26, y + (x + 80 < c->w - 40 ? 0 : 1));
    int tx = beside ? x + 82 : larger(0, (c->w - text_width(words) - 4) / 2), ty = beside ? ground(c) : ground(c) + 1;
    if (t > there + 200 && t < boo) bubble(c, "CADÊ TODO MUNDO?", beside ? tx : larger(0, x + 4), ty);
    if (party && t < boo + 3200) {
        int sx = beside ? tx : larger(0, (c->w - text_width("SURPRESA!") - 4) / 2);
        plate(c, "SURPRESA!", sx, ty + abs(wave(t, 400, 2)), frame(t, 300, 2) ? 'r' : 'm', 'w');
    } else if (t > wish && t < blow) bubble(c, "FAÇA UM PEDIDO", tx, ty);
    else if (party && t < end - 1200) plate(c, words, tx, ty + abs(wave(t, 1200, 1)), t > blow ? 'm' : 'w', t > blow ? 'w' : 'm');
    if (party) confetti(c, t - boo, 0, c->w, 90);
    return t < end;
}

bool perform_daily(Canvas *c, VisitorKind kind, long long t) {
    switch (kind) {
        case EGG_CAR: return egg_car(c, t);
        case FRIED_EGG: return fried_egg(c, t);
        case GAS_TRUCK: return gas_truck(c, t);
        case DELIVERY: return delivery(c, t);
        case LATE_BUS: return late_bus(c, t);
        case DRILL: return drill(c, t);
        case SLIPPER: return slipper(c, t);
        case PARASOL: return parasol(c, t);
        case ROACH: return roach(c, t);
        case BARBECUE: return barbecue(c, t);
        case CHEESE_BREAD: return cheese_bread(c, t);
        case CLOTHESLINE: return clothesline(c, t);
        case MONDAY: return monday(c, t);
        case BUG: return bug(c, t);
        case DUCK: return duck(c, t);
        case DEPLOY: return deploy(c, t);
        case KEYBOARD: return keyboard(c, t);
        case MUNDIAL: return mundial(c, t);
        case PAMONHA: return pamonha(c, t);
        case FOOTBALL: return football(c, t);
        case SHOPPING: return shopping(c, t);
        case VACUUM: return vacuum(c, t);
        case SIGNAL: return signal_hunt(c, t);
        case JOGGER: return jogger(c, t);
        case ICE_CREAM: return ice_cream(c, t);
        case MOSQUITO: return mosquito(c, t);
        case SOFA: return sofa(c, t);
        case QUEUE: return queue_line(c, t);
        case CHAPOLIN: return chapolin(c, t);
        case WEDNESDAY: return wednesday(c, t);
        case BIRTHDAY: return birthday(c, t);
        case SURPRISE: return surprise(c, t);
        default: return false;
    }
}
