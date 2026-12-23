#include "stage.h"

#include <math.h>
#include <stdlib.h>

/* ---- Drawings -------------------------------------------------------- */

static Art HAMMOCK_ART = {
    ".eee.eee.......eee.eee.", "eeeeeeeee.....eeeeeeeee", "e.EebeE.e.....e.EebeE.e",
    "....b.............b....", "....b.............b....", "....br...........rb....",
    "....b.rr.dds....rrb....", "....b..rrsksnn.rr.b....", "....b...rrrrrrrr..b....",
    "....b.....rrrr....b....", "....b.............b....", "....b.............b....",
    "...bb.............bb...", NULL
};
Art BUS_ART = {
    ".rrrrrrrrrrrrrrrrrrrrrrrrrrr..", "rrrrrrrrrrrrrrrrrrrrrrrrrrrrr.",
    "rcdcdcrcdcdcrcdcdcrcdcdcrccccr", "rcscscrcscscrcscscrcscscrccdcr",
    "rcscscrcscscrcscscrcscscrccscr", "rwwwwwwwwwwwwwwwwwwwwwwwwwwwwr",
    "rrrrrrrrrrrrrrrrrrrrrrrrrrrrry", "rrrrrrrrrrrrrrrrrrrrrrrrrrrrrr",
    "KrrKKKrrrrrrrrrrrrrrKKKrrrrrKK", "...KgK..............KgK.......",
    "...KKK..............KKK.......", NULL
};
static Art FLOAT = {
    "............dd.....dd.........", "............ss.y...ss...m.....",
    "...........mmmy...eeesss......", "...........mmm....eee.........",
    "yyyyyyyyyyyyyyyyyyyyyyyyyy....", "ykKkykKkyrrrrrrrrykKkykKky....",
    "yKkKyKkKyrwrwrwrryKkKyKkKyrrr.", "ykKkykKkyrrrrrrrrykKkykKkyrccr",
    "yyyyyyyyyyyyyyyyyyyyyyyyyyrccr", "mmmmmmmmmmmmmmmmmmmmmmmmmmrrrr",
    "mmmmmmmmmmmmmmmmmmmmmmmmmmrrry", "..KKK....KKK........KKK...KKK.",
    "..KgK....KgK........KgK...KgK.", "..KKK....KKK........KKK...KKK.", NULL
};
static Art RABBIT_A = {
    "....ww.ww.", "....wp.wp.", "....wp.wp.", "....wwwww.", "....wwkwwp", "w..wwwwww.",
    "wwwwwwww..", ".wwwwwww..", ".wwwwwww..", "..ww..ww..", NULL
};
static Art RABBIT_B = {
    "...ww.ww..", "...wp.wp..", "....wp.wp.", "....wwwww.", "....wwkwwp", "w..wwwwww.",
    "wwwwwwwww.", ".wwwwwwww.", "wwwwwww.w.", "ww......w.", NULL
};
static Art BASKET = {"..bbb..", ".b...b.", "bybrbnb", "bBbBbBb", ".bBbBb.", NULL};
static Art EGG = {".r.", "rwr", "yyy", ".y.", NULL};
static Art TOOTH_A = {
    "...wwww.wwww..", "..wwwwwwwwwww.", "..wwkwwwwkwww.", ".rwwkwwwwkwwwg", ".rwwwwwwwwwwwg",
    "rrwwwkkkkwwwsg", "rrwwwwwwwwwsyy", "rrwwwwwwwwww..", "rr.wwww.wwww..", "r..www...www..",
    "...kk.....kk..", NULL
};
static Art TOOTH_B = {
    "...wwww.wwww..", "..wwwwwwwwwww.", "..wwkwwwwkwww.", "..wwkwwwwkwwwg", ".rwwwwwwwwwwwg",
    ".rwwwkkkkwwwsg", "rrwwwwwwwwwsyy", "rrwwwwwwwwww..", "rrr.wwwwwww...", "rrr..wwwww....",
    "......kkkk....", NULL
};
static Art ROBOT_A = {
    "...!....", "...K....", ".gggggg.", ".gcggcg.", ".gggggg.", "..gkkg..", "gKKKKKKg", "g.KrKK.g",
    "g.KKKK.g", "..K..K..", "..K..K..", ".kk..kk.", NULL
};
static Art ROBOT_B = {
    "...!....", "...K....", ".gggggg.", ".gcggcg.", ".gggggg.", "..gkkg..", "gKKKKKKg", "g.KrKK.g",
    "..KKKK..", "...KK...", "...KK...", "...kkk..", NULL
};
static Art ENGINE = {
    "............kkk", "kkkkkk......kk.", "kccckk.y....kk.", "kccckkkkkkkkkk.", "kkkkkkkkkkkkkkk",
    "rrrrrrrrrrrrrrk", "kkkkkkkkkkkkkkr", ".KKK.KKK.KKK.rr", ".KgK.KgK.KgK..r", ".KKK.KKK.KKK...", NULL
};
static Art WAGON = {
    "bbbbbbbbbbbbbbb", "bccbccbccbccbbb", "bccbccbccbccbbb", "bbbbbbbbbbbbbbb", "yyyyyyyyyyyyyyy",
    "bbbbbbbbbbbbbbb", ".KKK......KKK..", ".KgK......KgK..", ".KKK......KKK..", NULL
};
static Art FLAG = {
    "rrrrwwwwwww", "rwwrkkkkkkk", "rrrrwwwwwww", "kkkkkkkkkkk", "wwwwwwwwwww", "kkkkkkkkkkk", NULL
};
static Art HORSE_A = {
    "............bb..", "...........dbbb.", "..........dbbkbb", ".........dbbbbbb", "d.bbbbbbbbbbb...",
    "dbbbbbbbbbbb....", "d.bbbbbbbbbb....", "..bbb....bbb....", ".bb.b....b.bb...", ".b...b...b...b..",
    ".k...k...k...k..", NULL
};
static Art HORSE_B = {
    "............bb..", "...........dbbb.", "..........dbbkbb", "d........dbbbbbb", "ddbbbbbbbbbbb...",
    ".dbbbbbbbbbb....", "..bbbbbbbbbb....", "..bbb....bbb....", "...bb....bb.....", "...bb....bb.....",
    "....k.....k.....", NULL
};
static Art RIDER = {"..kkk.", ".kkkkk", "..dkd.", "..sss.", ".nnnn.", "ynnnnn", ".nnnn.", ".wwwww", "..www.", "...kk.", NULL};
static Art GENERAL = {
    "..kkk..", ".kkkkk.", "..wsks.", "..wsss.", "..www..", ".nnnnn.", "s.nyn.s", "..nnn..", "..rrr..",
    "..r.r..", "..k.k..", NULL
};
static Art GENERAL_DOWN = {"....nnnn.....", "rrrrnynnwsks.", "krrrnnnnwsss.", NULL};
static Art KID_UP = {
    "s.dddd.s", "s.dsks.s", ".sssss.s", "..rrrrr.", "..rrr..", "..nnn..", ".n...n.", "k.....k", NULL
};
static Art KID_TUCK = {".dddd..", ".dsks..", ".ssss..", "srrrs..", ".rrnnn.", "..nnkk.", NULL};
static Art TRAMPOLINE_ART = {"nkkkkkkkkkkkkkkkn", "n...............n", "n...............n", NULL};
static Art CANDLE = {"wwww", "wwgw", "wwww", "wwgw", "wwww", NULL};
static Art GINGA_A = {
    "...dd....", "..ddd....", "..ddd..d.", ".dddddd..", "d.ddd....", "d.www....", "..wwww...", ".ww..ww..",
    ".w....ww.", "ww.....w.", NULL
};
static Art GINGA_B = {
    "...dd....", "..ddd....", "d.ddd....", ".dddddd..", "..ddd..d.", "..www....", "..www....", "..ww.w...",
    "..w..w...", ".ww..ww..", NULL
};
static Art HIGH_KICK = {
    ".........ww", "........ww.", "......www..", "..dd.www...", ".dd.www....", ".ddddw.....", "..ddww.....",
    ".d..ww.....", "d...ww.....", "....www....", NULL
};
static Art BERIMBAU = {
    ".........b.", "..dd....b.g", ".ddd...b..g", ".ddd..b...g", "yyyyydb...g", "yyydd.b...g", ".yyy.BBB..g",
    ".www.BBB..g", ".www..b..g.", ".w.w...bg..", ".w.w.......", "ww.ww......", NULL
};
static Art SURFER_SANTA = {
    "...rrr....", "..rrrrrw..", "..wkkkkk..", "..wssss...", "..wwwww...", ".sswwwss..", "s.sssss.s.",
    "s.sssss.bb", "..eyeye.bb", "..ey.ye...", "..s...s...", "..oo..oo..", NULL
};
static Art SURFBOARD = {"..yyyyyyyyyyyy..", "yyrrrrrrrrrrrryy", "yyrrrrrrrrrrrryy", "..yyyyyyyyyyyy..", NULL};
static Art LOVEBIRD_A = {
    "...ppp...", "..pppkp..", "..pppppo.", "pppppppp.", ".pmmpppp.", "..mmppp..", "....o.o..", NULL
};
static Art LOVEBIRD_B = {
    ".m.ppp...", ".mmppkp..", "..mmpppo.", "ppmmpppp.", ".ppppppp.", "..ppppp..", ".........", NULL
};
static Art HEART = {".rr.rr.", "rprrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r...", NULL};
static Art HEART_SMALL = {"r.r", "rrr", ".r.", NULL};
static Art HEN_A = {
    "........rr..", ".......wwww.", "w......wwkwo", "ww....wwwwr.", "wwwwwwwwww..", ".wwwggwwww..", "..wwwwwww...",
    "....o..o....", "...oo.oo....", NULL
};
static Art HEN_B = {
    "........rr..", ".......wwww.", "w......wwkwo", "ww....wwwwr.", "wwwwwwwwww..", ".wwwggwwww..", "..wwwwwww...",
    "....oo......", "....ooo.....", NULL
};
static Art DAD_A = {
    "...yyyy.", "...ysks.", "..serres", "...eee..", "...ddds.", "..dssks.", "..sssss.", "..nnnn..", ".snnnns.",
    "..nnnn..", "..KKKK..", ".KK..KK.", "KK....K.", "k.....kk", NULL
};
static Art DAD_B = {
    "...yyyy.", "...ysks.", "..seees.", "...eee..", "...ddds.", "..dssks.", "..sssss.", "..nnnn..", "..nsns..",
    "..nnnn..", "..KKKK..", "..KKKK..", "...KK...", "...kkk..", NULL
};
static Art JESTER = {
    "y...y...y", ".r.rmr.m.", ".rrrmmmm.", "..wwwww..", ".wkwwwkw.", ".wwwrwww.", ".wrwwwrw.", "..wrrrw..",
    ".mmmrrrr.", "wmmmrrrrw", ".mmmrrrr.", ".mm...rr.", "yy.....yy", NULL
};
static Art CODER = {
    "...ddd........", "..dddss.......", "..ddsks.......", "...sss....g...", "k.eeee...gg...", "k.eeeess.gg...",
    "k.eeee.ssgg...", "kkkkkk.bbbbbbb", "k.nnnnn....b..", "..kk..n....b..", ".kkkk.kk...b..", ".g..g......b..", NULL
};

/* ---- Scenes ---------------------------------------------------------- */

static bool fireworks(Canvas *c, long long t) {
    c->front = false;
    for (int i = 0; i < 44; i++) {
        long long own = t - i * 450;
        if (own < 0 || own > 3000) continue;
        unsigned id = noise((unsigned)i + c->seed);
        /* Mostly beside the digits, where nothing hides them. */
        int side = larger(14, c->scene->side), x = (int)(id % (unsigned)side);
        if (i % 3 == 1) x = c->w - 1 - x;
        if (i % 3 == 2) x = side + (int)(id % (unsigned)larger(1, c->w - 2 * side));
        int top = i % 3 == 2 ? c->h - 5 : c->h / 2 + (int)(id / 61 % (unsigned)(c->h * 3 / 10));
        if (own < 900) {
            int y = slide(0, top, (double)own / 900);
            for (int k = 0; k < 5; k++) dot(c, x, y - k, '*', 90 - k * 18);
            continue;
        }
        double age = (double)(own - 900) / 2100, grow = 1 - (1 - age) * (1 - age);
        char tone = "!*cepw"[id / 7 % 6];
        for (int ring = 1; ring <= 3; ring++)
            for (int k = 0; k < 14; k++) {
                double angle = k * 6.2832 / 14 + ring * 0.2, r = grow * ring * 3.6;
                if (age > 0.6 && noise((unsigned)(k + ring * 20) + (unsigned)(t / 90)) % 2) continue;
                dot(c, x + (int)lround(r * cos(angle)), top + (int)lround(r * sin(angle) - age * age * 5),
                    ring == 2 ? '*' : tone, (int)(100 * (1 - age * age)));
            }
    }
    c->front = true;
    if (t > 2500 && t < 21000) {
        const char *s = "FELIZ ANO NOVO!";
        plate(c, s, (c->w - text_width(s) - 4) / 2, slide(-8, 0, between(t, 2500, 3500)), 'k', '*');
    }
    return t < 23000;
}

static bool hammock(Canvas *c, long long t) {
    int middle = wing(c), x = middle - 11, y = slide(-14, footing(c, x, 23), between(t, 0, 1500) - between(t, 18000, 19500));
    stamp(c, HAMMOCK_ART, x, y);
    if (t > 2000 && t < 18000) {
        long long nap = t % 2400;
        if (nap > 400) text(c, "Z", x + 12 + (int)(nap / 900), y + 8 + (int)(nap / 500), 'w');
        if (t > 3500) plate(c, "SÓ DIA 2", x + 25, 0, 'w', 'r');
    }
    return t < 19500;
}

static bool bus(Canvas *c, long long t) {
    drizzle(c, t, 46);
    int x = at(t, 12) - 30, y = footing(c, x, 30) + (frame(t, 300, 5) == 0);
    stamp(c, BUS_ART, x, y);
    /* Somebody did not quite fit. */
    dot(c, x - 1, y + 6, 's', 100);
    dot(c, x - 2, y + 7 + frame(t, 300, 2), 's', 100);
    box(c, x - 1, y + 3, 1, 2, 'n', 100);
    if (t / 1000 % 6 > 1) say(c, "DÁ UM PASSINHO!", x - 2, y);
    return x - 66 < c->w;
}

static bool carnival(Canvas *c, long long t) {
    int x = at(t, 10) - 30, y = footing(c, x, 30), beat = frame(t, 240, 2);
    confetti(c, t, 0, c->w, 60);
    stamp(c, FLOAT, x, y + beat);
    music(c, x + 4, y + 16, t);
    music(c, x + 21, y + 15, t + 700);
    /* The mutt bought the costume too. */
    int dog = x - 22 + wave(t, 2400, 3), dy = footing(c, dog, 14) + frame(t, 130, 2);
    stamp(c, frame(t, 130, 2) ? DOG_A : DOG_B, dog, dy);
    for (int i = 0; i < 7; i++) box(c, dog + 3 + i, dy + 3, 1, 2, i & 1 ? 'y' : 'm', 100);
    if (t / 700 % 4 == 1) say(c, "AU!", dog, dy);
    return dog - 14 < c->w;
}

static bool rehearsal(Canvas *c, long long t) {
    /* Tiptoes in, notices the audience and runs back. */
    int stop = c->w * 2 / 5;
    long long arrive = (stop + 10) * 1000LL / 9, leave = arrive + 3600;
    if (t < arrive) {
        int x = at(t, 9) - 10, y = footing(c, x, 10);
        stamp(c, BASKET, x + 9, y + 2);
        stamp(c, frame(t, 380, 2) ? RABBIT_A : RABBIT_B, x, y + frame(t, 380, 2));
        return true;
    }
    int x = t < leave ? stop : stop - at(t - leave, 38), y = footing(c, x, 10);
    if (t < leave) {
        stamp(c, BASKET, x + 9, y + 2);
        stamp(c, RABBIT_A, x, y + (t < arrive + 500 ? 2 : 0));
        if (t < arrive + 900) text(c, "!", x + 13, y + 9, 'r');
        else say(c, "AINDA NÃO!", x, y);
    } else {
        turned(c, BASKET, x - 6, y + 2, true, 0);
        turned(c, frame(t, 120, 2) ? RABBIT_A : RABBIT_B, x, y + 2 * frame(t, 120, 2), true, 0);
    }
    return x > -20;
}

static bool easter_run(Canvas *c, long long t) {
    int x = at(t, 11) - 10, hop = abs(wave(t, 900, 3)), y = footing(c, x, 10);
    int follower = x - 44, fy = footing(c, follower, 14);
    /* Every egg lost by the rabbit is a snack for the next in line. */
    for (int egg = -40; egg < c->w; egg += 11)
        if (egg < x - 1 && egg > follower + 12) {
            int fall = smaller(4, x - 1 - egg);
            dressed(c, EGG, egg, footing(c, egg - 1, 5) + 4 - fall, egg % 2 ? "rn" : "rmye");
        }
    stamp(c, BASKET, x + 9, y + 2 + hop);
    stamp(c, hop > 1 ? RABBIT_B : RABBIT_A, x, y + hop);
    stamp(c, frame(t, 260, 2) ? CAPYBARA_A : CAPYBARA_B, follower, fy);
    if (t / 1000 % 4 == 2) say(c, "NHAC!", follower, fy);
    return follower - 12 < c->w;
}

static bool tooth(Canvas *c, long long t) {
    int x = at(t, 11) - 14, y = footing(c, x, 14);
    stamp(c, frame(t, 260, 2) ? TOOTH_A : TOOTH_B, x, y + frame(t, 260, 2));
    if (t / 1000 % 6 > 2) say(c, "TIRA O QUÊ?!", x, y);
    return x - 50 < c->w;
}

static bool day_off(Canvas *c, long long t) {
    int stop = c->w * 3 / 10;
    long long arrive = (stop + 8) * 1000LL / 10, leave = arrive + 6000;
    long long walked = t < arrive ? t : t < leave ? arrive : t - 6000;
    bool resting = t >= arrive && t < leave;
    int x = at(walked, 10) - 8, y = footing(c, x, 8);
    if (resting) y -= y > 2 ? 2 : 0;
    stamp(c, resting || frame(t, 300, 2) ? ROBOT_A : ROBOT_B, x, y);
    /* The sign goes on strike too. */
    const char *s = t / 1500 % 3 == 2 ? "DE FOLGA!" : "HOJE NÃO";
    box(c, x - 2, y + 2, 1, 8, 'b', 100);
    plate(c, s, x - 2 - text_width(s) - 2, y, 'y', 'k');
    return x - 40 < c->w;
}

static bool carpet(Canvas *c, long long t) {
    int width = smaller(66, c->w - 40), left = (c->w - width) / 2, low = ground(c);
    int done = slide(0, width, between(t, 500, 9500));
    double fade = between(t, 23000, 25000);
    for (int x = 0; x < done; x++)
        for (int y = 0; y < 7; y++) {
            int u = (x + 60) % 14 - 7, v = y - 3, d = abs(u) + abs(v);
            char tone = y == 0 || y == 6 ? (x / 2 % 2 ? 'r' : 'y') : d < 2 ? 'w' : d < 4 ? 'm' : d < 6 ? 'e' : d < 8 ? 'n' : 'o';
            if ((double)(noise((unsigned)(x * 9 + y)) % 100) / 100 >= fade) dot(c, left + x, low + y, tone, 100);
        }
    if (t < 9500) {
        /* Still sprinkling the sawdust. */
        for (int i = 0; i < 8; i++)
            dot(c, left + done + (int)(noise((unsigned)i + (unsigned)(t / 120)) % 4), low + 2 + (int)((t / 60 + i * 3) % 12), "rymeno"[i % 6], 100);
    }
    if (t > 11000) {
        int x = at(t - 11000, 9) + left - 26;
        for (int p = left; p < smaller(x, left + width - 2); p += 5) box(c, p, low + 2 + p / 5 % 2 * 2, 2, 1, 'k', 100 - (int)(100 * fade));
        stamp(c, frame(t, 260, 2) ? CAT_WALK_A : CAT_WALK_B, x, low + 3);
        if (t > 15500 && t < 18500) bubble(c, "OPS", x + 14, low + 3);
        return x < c->w;
    }
    return true;
}

static bool steam_train(Canvas *c, long long t) {
    int x = at(t, 14) - 15, y = smaller(ground(c) + 3, footing(c, x, 15));
    c->front = true;
    for (int i = -80; i < 20; i++) dot(c, x + i, y - 1, i & 1 ? 'K' : 'b', 100);
    stamp(c, WAGON, x - 34, y);
    stamp(c, WAGON, x - 17, y);
    dot(c, x - 1, y + 3, 'K', 100);
    dot(c, x - 18, y + 3, 'K', 100);
    dot(c, x - 19, y + 3, 'K', 100);
    fumes(c, x + 13, y + 11, 24, t);
    stamp(c, ENGINE, x, y + (frame(t, 200, 4) == 0));
    box(c, x - 36, y + 4, 1, 14, 'K', 100);
    for (int r = 0; FLAG[r]; r++)
        for (int i = 0; FLAG[r][i]; i++) dot(c, x - 37 - i, y + 17 - r + wave(t + i * 90, 900, 0.7), FLAG[r][i], 100);
    if (t / 1000 % 5 < 2) bubble(c, "PIUÍ!", x + 16, y + 2);
    return x - 50 < c->w;
}

static void mounted(Canvas *c, long long t, int x, int y, bool rider) {
    int pace = frame(t, 170, 2);
    stamp(c, pace ? HORSE_A : HORSE_B, x, y + pace);
    if (rider) stamp(c, RIDER, x + 4, y + pace + 5);
}

static bool cry(Canvas *c, long long t) {
    int stop = c->w * 9 / 20;
    long long arrive = (stop + 16) * 1000LL / 22, leave = arrive + 5000;
    long long moving = t < arrive ? t : t < leave ? arrive : t - 5000;
    int x = at(moving, 22) - 16, y = footing(c, x, 16);
    bool still = t >= arrive && t < leave;
    mounted(c, still ? 0 : t, x, y, true);
    for (int i = 0; i < 6; i++) dot(c, x + 9 + i / 3, y + 9 + i + (still && frame(t, 300, 2)), i ? 'g' : 'y', 100);
    if (still && t > arrive + 500) say(c, t < arrive + 2500 ? "INDEPENDÊNCIA" : "OU CAFÉ!", x, y);
    return x < c->w;
}

static bool trampoline(Canvas *c, long long t) {
    int middle = wing(c), base = footing(c, middle - 8, 17);
    int y = slide(-6, base, between(t, 0, 1000) - between(t, 21000, 22000));
    stamp(c, TRAMPOLINE_ART, middle - 8, y);
    if (t < 1000 || t > 20800) return t < 22000;
    /* Each jump takes a bit longer and goes higher. */
    long long own = t - 1000;
    int jump = 0;
    long long length = 900;
    while (own >= length) { own -= length; jump++; length = smaller(3400, 900 + jump * 420); }
    double f = (double)own / (double)length;
    int high = smaller(c->h + 6, 5 + jump * 7), up = (int)(4 * f * (1 - f) * high);
    stamp(c, up > high * 2 / 3 ? KID_TUCK : KID_UP, middle - 7, y + 3 + up);
    dressed(c, frame(t, 900, 2) ? KID_TUCK : KID_UP, middle + 2, y + 3 + abs(wave(t, 1500, 5)), "rmdk");
    if (jump >= 3 && f > 0.35) plate(c, jump % 2 ? "MAIS ALTO!" : "UHUUU!", middle + 12, 0, 'w', 'r');
    return true;
}

static bool candles(Canvas *c, long long t) {
    /* A quiet one, for those who are missed. */
    double show = between(t, 0, 2500) - between(t, 23500, 26000);
    int step = 11, left = c->w / 2 - 2 * step - 2;
    for (int i = 0; i < 5; i++) {
        int x = left + i * step, tall = (i % 2 ? -1 : 0) + slide(-8, ground(c), show);
        stamp(c, CANDLE, x, tall);
        int sway = frame(t + i * 310, 420, 3) == 2;
        for (int k = -3; k <= 4; k++)
            for (int j = -1; j < 5; j++) dot(c, x + 1 + k, tall + 6 + j, '*', (int)(show * (26 - 5 * (abs(k) + abs(j - 1)))));
        dot(c, x + 1, tall + 5, 'k', 100);
        dot(c, x + 1, tall + 6, 'o', 100);
        dot(c, x + 2, tall + 6, 'o', 100);
        dot(c, x + 1 + sway, tall + 7, '*', 100);
        dot(c, x + 1 + sway, tall + 8, '*', 80);
    }
    for (int i = 0; i < 22; i++) {
        unsigned own = noise((unsigned)i + 300u);
        int x = (int)((own + (unsigned)(t / (90 + own % 60))) % (unsigned)(c->w + 20)) - 10;
        int y = c->h - 1 - (int)((own / 71 + (unsigned)(t / (190 + own % 90))) % (unsigned)c->h) + wave(t + own % 3000, 3000, 2);
        dot(c, x, y, i % 3 ? 'w' : 'p', (int)(90 * show));
        dot(c, x + 1, y, i % 3 ? 'w' : 'p', (int)(60 * show));
    }
    return t < 26000;
}

static bool marshal(Canvas *c, long long t) {
    int stop = c->w * 2 / 5;
    const long long fall = (stop + 16) * 1000LL / 20;
    int x = at(t, 20) - 16;
    if (t < fall) {
        mounted(c, t, x, footing(c, x, 16), true);
        return true;
    }
    if (x < c->w + 4) mounted(c, t, x, footing(c, x, 16), false);
    int y = footing(c, stop, 13);
    long long own = t - fall;
    if (own < 700) {
        turned(c, RIDER, stop + 4, y + slide(9, 0, between(own, 0, 700)), false, (int)(own / 180));
    } else if (own < 3000) {
        stamp(c, GENERAL_DOWN, stop, y);
        for (int i = 0; i < 3; i++) dot(c, stop + 9 + wave(t + i * 300, 900, 4), y + 5 + i % 2, '*', 100);
    } else {
        int gone = own < 8500 ? 0 : at(own - 8500, 12);
        stamp(c, GENERAL, stop + gone, footing(c, stop + gone, 7) + (gone ? frame(t, 200, 2) : 0));
        if (own > 3600 && own < 8000) say(c, own < 5800 ? "FOI DE PROPÓSITO" : "VIVA!", stop, y);
        return stop + gone < c->w;
    }
    return true;
}

static bool capoeira(Canvas *c, long long t) {
    double show = between(t, 0, 1200) - between(t, 22000, 23200);
    int left = larger(4, c->w / 6), y = slide(-13, ground(c), show);
    stamp(c, BERIMBAU, left, y + frame(t, 600, 2) % 2);
    music(c, left + 12, y + 9, t);
    int a = left + 19 + wave(t, 2600, 2), b = left + 36 - wave(t, 2600, 2);
    long long turn = t % 5200;
    bool kick = turn > 2000 && turn < 2900, reply = turn > 3800 && turn < 4700;
    stamp(c, kick ? HIGH_KICK : frame(t, 520, 2) ? GINGA_A : GINGA_B, a, y);
    /* One ducks while the other kicks. */
    c->swap = "wy";
    turned(c, reply ? HIGH_KICK : frame(t, 520, 2) ? GINGA_B : GINGA_A, b - (reply ? 2 : 0), y - (kick ? 3 : 0), true, 0);
    c->swap = NULL;
    if (t > 4000 && t % 6000 < 2200 && t < 21000) bubble(c, "AXÉ!", b + 12, 0);
    return t < 23200;
}

static bool beach_santa(Canvas *c, long long t) {
    int x = at(t, 9) - 16, y = footing(c, x, 10);
    turned(c, SURFBOARD, x - 5, y, false, 1);
    stamp(c, SURFER_SANTA, x, y + frame(t, 340, 2));
    for (int i = 0; i < 3; i++) dot(c, x + 8, y + 5 + i, i == 2 ? 'r' : 'w', 100);
    if (t / 1000 % 7 > 2) say(c, t / 7000 % 2 ? "SÓ ANO QUE VEM" : "FÉRIAS!", x - 5, y);
    return x - 24 < c->w;
}

static bool valentines(Canvas *c, long long t) {
    int middle = c->w / 2, y = c->digits->top;
    double come = between(t, 0, 4500), go = between(t, 15000, 19000);
    bool flying = come < 1 || go > 0;
    int hop = flying ? wave(t, 900, 1) + 1 : 0, lift = slide(0, 6, go);
    int ax = slide(-10, middle - 9, come) + slide(0, middle + 14, go);
    int bx = slide(c->w, middle, come) + slide(0, middle + 14, go);
    bool flap = flying && frame(t, 160, 2);
    c->swap = "pcmn";
    stamp(c, flap ? LOVEBIRD_B : LOVEBIRD_A, ax, y + hop + lift);
    c->swap = NULL;
    turned(c, flap ? LOVEBIRD_B : LOVEBIRD_A, bx, y + hop + lift, go <= 0, 0);
    if (t > 5000)
        for (int i = 0; i < 9; i++) {
            unsigned own = noise((unsigned)i + 60u);
            int side = larger(16, c->scene->side), x = (int)(own % (unsigned)(side - 6)), up = (int)((t - 5000) / 170) - i * 5;
            if (i & 1) x = c->w - 8 - x;
            if (up > 0) stamp(c, i % 3 ? HEART_SMALL : HEART, x + wave(t + own % 900, 2100, 2), up);
        }
    if (t > 6000 && t < 14500) {
        const char *s = "MEU AMOR!";
        plate(c, s, (c->w - text_width(s) - 4) / 2, 0, 'w', 'r');
    }
    return t < 19000;
}

static bool mothers(Canvas *c, long long t) {
    int x = at(t, 9) - 12, y = footing(c, x, 12);
    stamp(c, frame(t, 260, 2) ? HEN_A : HEN_B, x, y);
    for (int i = 0; i < 5; i++) {
        /* The last one got distracted and has to run. */
        int late = i == 4 ? 5 + wave(t, 4200, 5) : 0, cx = x - 7 - i * 6 - late;
        stamp(c, CHICK, cx, footing(c, cx, 4) + (frame(t + i * 110, i == 4 ? 150 : 260, 2)));
    }
    if (t / 1000 % 6 > 3) say(c, "MÃE! MÃE!", x - 44, footing(c, x - 50, 8));
    else if (t / 1000 % 6 < 2) bubble(c, "TE AMO", x + 14, y + 2);
    return x - 76 < c->w;
}

static bool fathers(Canvas *c, long long t) {
    int sway = wave(t, 2600, 4), x = at(t, 15) - 9 + sway, y = footing(c, x, 8);
    stamp(c, frame(t, 170, 2) ? DAD_A : DAD_B, x, y + frame(t, 170, 2));
    if (t / 1000 % 5 > 1) say(c, "MAIS RÁPIDO!", x, y);
    else say(c, "UFA...", x, y);
    return x - 54 < c->w;
}

static bool prank(Canvas *c, long long t) {
    /* The digits run backwards meanwhile: see visitors_lag(). */
    int middle = wing(c), x = middle - 4, base = footing(c, x, 9);
    double show = between(t, 1000, 1800) - between(t, 13000, 13800);
    int laugh = t > 6000 ? frame(t, 160, 2) : 0;
    stamp(c, JESTER, x, slide(-15, base, show) + laugh);
    if (t > 2300 && t < 5600) plate(c, "UÉ?!", x + 11, 0, 'w', 'k');
    if (t > 6000 && t < 13000) {
        plate(c, "MENTIRA!", x + 11, 0, 'y', 'r');
        confetti(c, t - 6000, 0, larger(20, c->scene->side), 24);
    }
    return t < 13800;
}

static bool programmers(Canvas *c, long long t) {
    int x = at(t, 11) - 14, y = footing(c, x, 14);
    stamp(c, CODER, x, y);
    dot(c, x + 7 + frame(t, 120, 2), y + 6, 's', 100);
    steam(c, x + 12, y + 5, 5, t);
    dot(c, x + 12, y + 5, 'w', 100);
    for (int i = 0; i < 3; i++) dot(c, x - 2 - i * 2, y + i % 2, 'g', 70 - i * 20);
    if (t / 1000 % 8 > 1) say(c, t / 8000 % 2 ? "SÓ MAIS 5 MIN" : "OLÁ, MUNDO!", x, y);
    return x - 56 < c->w;
}

bool perform_holiday(Canvas *c, VisitorKind kind, long long t) {
    switch (kind) {
        case FIREWORKS: return fireworks(c, t);
        case HAMMOCK: return hammock(c, t);
        case BUS: return bus(c, t);
        case CARNIVAL: return carnival(c, t);
        case REHEARSAL: return rehearsal(c, t);
        case EASTER: return easter_run(c, t);
        case TOOTH: return tooth(c, t);
        case DAY_OFF: return day_off(c, t);
        case CARPET: return carpet(c, t);
        case STEAM_TRAIN: return steam_train(c, t);
        case CRY: return cry(c, t);
        case TRAMPOLINE: return trampoline(c, t);
        case CANDLES: return candles(c, t);
        case MARSHAL: return marshal(c, t);
        case CAPOEIRA: return capoeira(c, t);
        case BEACH_SANTA: return beach_santa(c, t);
        case VALENTINES: return valentines(c, t);
        case MOTHERS: return mothers(c, t);
        case FATHERS: return fathers(c, t);
        case PRANK: return prank(c, t);
        case PROGRAMMERS: return programmers(c, t);
        default: return false;
    }
}
