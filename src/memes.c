#include "stage.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* Old jokes, retold in pixels. */

/* ---- Drawings -------------------------------------------------------- */

static Art GAZER_A = {
    ".dd.k..", ".ddsss.", "..sss..", ".eeeee.", "s.eee.s", "..eee..", "..nnn..", ".nn.nn.", "nn...n.",
    "k....kk", NULL
};
static Art GAZER_B = {
    ".dd.k..", ".ddsss.", "..sss..", "..eee..", ".seees.", "..eee..", "..nnn..", "..nnn..", "...nn..",
    "...kk..", NULL
};
static Art GAZER_LOOK = {
    "..dddd.", "..dsks.", "..ssss.", ".eeeee.", "s.eee.s", "..eee..", "..nnn..", ".nn.nn.", "nn...n.",
    "k....kk", NULL
};
static Art WORKER_A = {
    "..kkkk.", "..ksks.", "..ssss.", ".wwrww.", "s.wrw.s", "..www..", "..KKK..", ".KK.KK.", "KK...K.",
    "k....kk", NULL
};
static Art WORKER_B = {
    "..kkkk.", "..ksks.", "..ssss.", "..wrw..", ".swrws.", "..www..", "..KKK..", "..KKK..", "...KK..",
    "...kk..", NULL
};
static Art DONKEY_A = {
    "............g..g...", "............gg.gg..", "............gg.gg..", "...........Kgggggg.",
    "..........KKggkgggg", ".........KKgggggwww", "..ggggggggggggg.www", ".gggggggggggggg....",
    "Kgggggggggggggg....", "K.ggggggggggggg....", "K.gggg....gggg.....", "k.gg.gg...gg.gg....",
    "..gg..gg..gg..gg...", "..kk..kk..kk..kk...", NULL
};
static Art DONKEY_B = {
    "............g..g...", "............gg.gg..", "............gg.gg..", "...........Kgggggg.",
    "..........KKggkgggg", ".........KKgggggwww", "..ggggggggggggg.www", ".gggggggggggggg....",
    "Kgggggggggggggg....", "K.ggggggggggggg....", "K..gggg...gggg.....", "k...ggg....ggg.....",
    "....ggg....ggg.....", "....kkk....kkk.....", NULL
};
static Art PLAIN_CLOUD = {
    "........wwww.......", "......wwwwwwww.....", "...wwwwwwwwwwwww...", "..wwwwwwwwwwwwwww..",
    ".wwwwwwwwwwwwwwwww.", "wwwwwwwwwwwwwwwwwww", ".cwwwwwcwwwwwcwwwc.", "...cccc.ccccc.ccc..", NULL
};

static Art REX_SHUT = {
    "...........eeeeee...", "..........eeeeeeee..", "..........eewkeeeee.", "..........eewweeeeee",
    "..........eeeeeeeeEe", "..........eeeewewewe", "..........eeeeeeeee.", ".........eeeeeee....", NULL
};
static Art REX_OPEN = {
    "...........eeeeee...", "..........eeeeeeee..", "..........eewkeeeee.", "..........eewweeeeee",
    "..........eeeeeeeeEe", "..........eeerwrwrw.", "..........eerrrr....", ".........eeeeeewew..", NULL
};
static Art REX_BODY_A = {
    "E........eeeeee.....", "EE......eeeeeBB.....", "eE.....eeeeeBBBee...", "eee...eeeeeeBBB.e...",
    ".eeeeeeeeeeeBBB.....", "..eeeeeeeeeeBB......", "...eeeeeeeeee.......", "......eee.eee.......",
    "......eee..eee......", "......ee....ee......", "......eee...eee.....", NULL
};
static Art REX_BODY_B = {
    "E........eeeeee.....", "EE......eeeeeBB.....", "eE.....eeeeeBBBee...", "eee...eeeeeeBBB.e...",
    ".eeeeeeeeeeeBBB.....", "..eeeeeeeeeeBB......", "...eeeeeeeeee.......", "......eeeeee........",
    ".......eeeee........", "........eeee........", "........eeeee.......", NULL
};
static Art BOW = {"pp..pp", "pprrpp", "pp..pp", NULL};
static Art HEART = {"rr.rr", "rrrrr", ".rrr.", "..r..", NULL};
static Art TRIKE_A = {
    "...............dbb........", "..............dbbbb..w....", "..............dbbbbb.ww...",
    "....bbbbbbb...dbbbbbbbw..w", "..bbbbbbbbbbb.dbbbwkbbb.ww", ".bbbbbbbbbbbbbdbbbwwbbbbw.",
    "bbbbbbbbbbbbbbbdbbbbbbbbb.", "bbbbbbbbbbbbbbbbbbbbbbbbbB", "b.bbbbbbbbbbbbbbbb..bbbBB.",
    "..bbbbbbbbbbbbbb..........", "..bbbb.....bbbb...........", "..bbb.......bbb...........",
    "..ddd.......ddd...........", NULL
};
static Art TRIKE_B = {
    "...............dbb........", "..............dbbbb..w....", "..............dbbbbb.ww...",
    "....bbbbbbb...dbbbbbbbw..w", "..bbbbbbbbbbb.dbbbwkbbb.ww", ".bbbbbbbbbbbbbdbbbwwbbbbw.",
    "bbbbbbbbbbbbbbbdbbbbbbbbb.", "bbbbbbbbbbbbbbbbbbbbbbbbbB", "b.bbbbbbbbbbbbbbbb..bbbBB.",
    "..bbbbbbbbbbbbbb..........", "....bbb...bbbb............", "....bbb...bbb.............",
    "....ddd...ddd.............", NULL
};
static Art GIRAFFE = {
    "...b.b..", "...yyy..", "...ykyyy", "...yyyyy", "..yyy...", "..yby...", "..yyy...", "..yyb...",
    "..byy...", "..yyy...", NULL
};
static Art ELEPHANT = {
    "..ggggg...", ".ggggggg..", "KKgggkggg.", "KKggggggg.", "KKggggwggg", ".Kgggg..gg", NULL
};
static Art LION = {".bbbbb.", "bbyyybb", "bbykyyb", "bbyyykb", "bbyyyb.", NULL};
/* The choir faces whoever is watching. */
static Art SINGER = {
    ".ddddd.", ".sksks.", ".sssss.", "..sss..", ".rrrrr.", "srrrrrs", ".rrrrr.", "..nnn..", "..n.n..", ".kk.kk.", NULL
};
static Art SINGER_GIRL = {
    ".ddddd.", "dsksksd", "dsssssd", "d.sss.d", ".ppppp.", "sppppps", "..ppp..", ".ppppp.", ".pwpwp.", "..k.k..", NULL
};
static Art SINGER_GRANNY = {
    "..ggg..", ".ggggg.", ".sksks.", ".sssss.", ".mmmmm.", "smmmmms", ".mmmmm.", ".mwmwm.", "mmmmmmm", "..r.r..", NULL
};
static Art RUNNER_A = {
    "..dddd.", "..dsks.", "..ssss.", ".rrrrr.", "s.rrr.s", "..rrr..", "..nnn..", ".nn.nn.", "nn...n.", "k....kk", NULL
};
static Art RUNNER_B = {
    "..dddd.", "..dsks.", "..ssss.", "..rrr..", ".srrrs.", "..rrr..", "..nnn..", "..nnn..", "...nn..", "...kk..", NULL
};
static Art RUNNER_GIRL_A = {
    "..dddd.", ".ddsks.", ".ddsss.", ".dpppp.", ".sppps.", "..ppp..", ".ppppp.", ".pwpwp.", ".s...s.", ".kk..kk", NULL
};
static Art RUNNER_GIRL_B = {
    "..dddd.", ".ddsks.", ".ddsss.", ".dpppp.", ".sppps.", "..ppp..", ".ppppp.", ".pwpwp.", "...s...", "...kk..", NULL
};
static Art RUNNER_GRANNY_A = {
    ".ggg...", "ggggg..", ".gsks..", ".ssss..", "mmmmms.", "mmmmm..", "mmmmm..", "mwmwm..", "mmmmmm.", ".r..rr.", NULL
};
static Art RUNNER_GRANNY_B = {
    ".ggg...", "ggggg..", ".gsks..", ".ssss..", "mmmmms.", "mmmmm..", "mmmmm..", "mwmwm..", "mmmmmm.", "..rr...", NULL
};
static Art SANTA_HAT = {"..rrr..", ".rrrrww", "wwwwwww", NULL};
static Art STRAW_HAT = {"...yyy...", "...rrr...", "yyyyyyyyy", NULL};
static Art CAP = {".nnnn..", "nnnnnnn", NULL};
static Art EMPTY_ROLL = {".BBB..", "BdddB.", "BBBBBw", "BBBBBw", "BBBBB.", ".BBB..", NULL};
static Art NEWSPAPER = {"wwwwwww", "wkkkkkw", "wwwwwww", "wKKwKKw", "wKKwwww", "wwwwKKw", "wwwwwww", NULL};
static Art CHAYOTE = {"..E..", ".eee.", ".eEe.", "eeeee", "eEeEe", ".eee.", NULL};
static Art COB = {"..BB..", ".ByBB.", ".BByB.", ".yBBB.", "eBByBe", "eeBBee", "..ee..", NULL};
static Art PALM = {
    "..eee...eee..", ".eEEee.eEEee.", "eE..eEeEe..Ee", "e...eebee...e", "...ee.b.ee...", "...e..bb.e...",
    "......bb.....", "......bb.....", ".....bb......", ".....bb......", ".....bb......", ".....bb......", NULL
};

/* ---- Words ----------------------------------------------------------- */

static int under_digits(const Canvas *c) { return c->digits->top - 10 * c->digits->scale; }

/* Everything at once if there is room, on one line or on a few, and
 * otherwise a line after the other. Each one shares the time available. */
static void quote(Canvas *c, const char *const *lines, int x, long long t, long long from, long long to) {
    if (t < from || t >= to) return;
    int count = 0, tall = 0, wide = 0, whole = -1;
    for (; lines[count]; count++) {
        tall += text_height(lines[count]);
        wide = larger(wide, text_width(lines[count]) + 4);
        whole += text_width(lines[count]) + 5;
    }
    /* Clear of the digits and of the date under them. */
    int y = smaller(ground(c), under_digits(c) - 5 - tall);
    if (y >= 0 && wide <= c->w) {
        x = larger(0, smaller(x, c->w - wide));
        box(c, x + 1, y, wide - 2, tall, 'w', 100);
        box(c, x, y + 1, wide, tall - 2, 'w', 100);
        for (int i = 0, top = y + tall; i < count; i++) {
            top -= text_height(lines[i]);
            /* Even when the scene is mirrored, words start at their left. */
            text(c, lines[i], x + 2 + (c->mirror ? wide - 4 - text_width(lines[i]) : 0), top + 1, 'k');
        }
        return;
    }
    y = ground(c);
    if (x + whole <= c->w) {
        box(c, x + 1, y, whole - 2, 9, 'w', 100);
        box(c, x, y + 1, whole, 7, 'w', 100);
        for (int i = 0, along = 2; i < count; i++) {
            int size = text_width(lines[i]);
            text(c, lines[i], c->mirror ? x + whole - along - size : x + along, y + 1, 'k');
            along += size + 5;
        }
    } else {
        const char *line = lines[smaller(count - 1, (int)((t - from) * count / (to - from)))];
        bubble(c, line, larger(0, smaller(x, c->w - bubble_width(line))), y);
    }
}
#define QUOTE(c, x, t, from, to, ...) quote(c, (const char *const[]){__VA_ARGS__, NULL}, x, t, from, to)

/* ---- People and clouds ------------------------------------------------ */

static bool daydream(Canvas *c, long long t) {
    const int stop = ground(c) ? c->w * 22 / 100 : larger(6, c->scene->side / 3);
    const long long here = (stop + 8) * 1000LL / 12, second = here + 4600, change = second + 1200;
    const long long quiet = second + 4200, met = quiet + 500, leave = met + 6800;
    int x = t < here ? at(t, 12) - 8 : t < leave ? stop : stop + at(t - leave, 14), y = footing(c, x, 7);

    /* The cloud goes along with him, and has a mind of its own. */
    int cx = smaller(at(t, 12) - 19, stop - 4) + at(larger(0, (int)(t - here)), 1), cy = c->h - 17;
    if (t > leave) cx += at(t - leave, 5);
    double shape = between(t, change, change + 900);
    for (int k = 0; k < 2; k++) {
        const char *const *art = k ? DONKEY_A : PLAIN_CLOUD;
        for (int r = 0; art[r]; r++)
            for (int i = 0; art[r][i]; i++) {
                if (art[r][i] == '.') continue;
                char tone = art[r][i] == 'k' ? 'K' : art[r][i] == 'K' || art[r][i] == 'c' ? 'c' : 'w';
                dot(c, cx + i, cy + art_height(art) - 1 - r + (k ? 0 : 3), tone, (int)(92 * (k ? shape : 1 - shape)));
            }
    }

    /* Somebody he knows, coming the other way. */
    int px = stop + 52 - at(t - met, 13);
    if (t > quiet - 200 && px > -20) {
        int py = footing(c, px, 7), pace = frame(t, 230, 2);
        long long since = t - met;
        bool beast = since > 0 && since < 4900;
        if (beast) {
            /* Still wearing the tie. */
            int dy = footing(c, px - 6, 19);
            turned(c, pace ? DONKEY_A : DONKEY_B, px - 6, dy, true, 0);
            box(c, px - 1, dy + 4, 1, 4, 'r', 100);
        } else turned(c, pace ? WORKER_A : WORKER_B, px, py, true, 0);
        long long puff = since < 2000 ? since : since - 4900;
        if (puff > -150 && puff < 450)
            for (int i = 0; i < 26; i++) {
                double angle = i * 6.2831853 / 13, far = 3 + (i & 1) * 3 + (double)(puff + 150) / 80;
                box(c, px + 3 + (int)lround(far * 1.3 * cos(angle)), py + 6 + (int)lround(far * sin(angle)), 2, 2, 'w', 90);
            }
    }

    bool walking = t < here || t > leave;
    stamp(c, walking && frame(t, 260, 2) ? GAZER_B : t > quiet && !walking ? GAZER_LOOK : GAZER_A, x, y);
    QUOTE(c, x + 12, t, here - 300, second - 300, "HÁ PESSOAS QUE SÃO", "COMO AS NUVENS,");
    QUOTE(c, x + 12, t, second, quiet, "ÀS VEZES OLHO", "E VEJO UM ANIMAL");
    return x < c->w && t < leave + 30000;
}

/* ---- Dinosaurs ------------------------------------------------------- */

typedef struct {
    const char *colors;
    bool left, walks, talks, bow;
} Rex;

static const char *const SOOT = "ekEKBKbkdKrK";

static void rex(Canvas *c, Rex r, int x, int y, long long t) {
    c->swap = r.colors;
    turned(c, r.walks && frame(t, 230, 2) ? REX_BODY_B : REX_BODY_A, x, y, r.left, 0);
    turned(c, r.talks && frame(t, 200, 2) ? REX_OPEN : REX_SHUT, x, y + 11, r.left, 0);
    if (t % 2900 < 160) box(c, r.left ? x + 6 : x + 12, y + 15, 2, 2, 'e', 100);
    c->swap = r.colors == SOOT ? "pKrk" : NULL;
    if (r.bow) stamp(c, BOW, r.left ? x + 5 : x + 9, y + 18);
    c->swap = NULL;
}

static void trike(Canvas *c, int x, int y, bool left, bool walks, bool sooty, long long t) {
    c->swap = sooty ? SOOT : NULL;
    turned(c, walks && frame(t, 260, 2) ? TRIKE_B : TRIKE_A, x, y, left, 0);
    c->swap = NULL;
}

/* A path that begins above the header. Grows on its way down. */
static void falling_star(Canvas *c, long long t, long long from, long long hit, int x, int y) {
    if (t < from || t > hit) return;
    double f = (double)(t - from) / (double)(hit - from);
    int reach = larger(c->h * 45 / 100, c->scene->side * 2 / 3), radius = 1 + (int)(f * 4.5), tail = 14 + (int)(f * 26);
    double hx = x - (1 - f) * reach, hy = y + (1 - f) * (c->h + 6 - y);
    double sx = -reach, sy = c->h + 6 - y, size = sqrt(sx * sx + sy * sy);
    for (int i = tail; i >= 0; i--) {
        int wide = i ? larger(0, radius * (tail - i) / tail) : radius;
        int mx = (int)lround(hx + sx * i / size), my = (int)lround(hy + sy * i / size);
        char tone = i < tail / 4 ? '*' : i < tail * 3 / 5 ? 'o' : '!';
        for (int j = -wide; j <= wide; j++)
            for (int k = -wide; k <= wide; k++)
                if (j * j + k * k <= wide * wide + 1) dot(c, mx + j, my + k, i ? tone : 'w', i ? 90 - i * 70 / tail : 100);
    }
}

/* One flash, quick to come and slow to go, over the smoking hole. */
static void crater(Canvas *c, long long since, int x, int y) {
    if (since < 0) return;
    for (int i = -11; i <= 11; i++) box(c, x + i, y - 1, 1, 2 + (abs(i) > 6 && abs(i) < 10), abs(i) < 7 ? 'k' : 'K', 100);
    for (int i = -5; i <= 5; i++)
        if (noise((unsigned)(i + 60) + (unsigned)(since / 220)) % 3 == 0) dot(c, x + i, y, i & 1 ? 'o' : '!', 100);
    int fade = 80 - (int)smaller(80, (int)(since / 160));
    for (int i = 0; i < 16; i++) {
        int age = (int)((since / 90 + i * 3) % 48), size = 1 + age / 9;
        int px = x + wave(since + i * 370, 2600, 1 + age / 9), py = y + 2 + age;
        for (int j = -size; j <= size; j++)
            for (int k = -size; k <= size; k++)
                if (j * j + k * k <= size * size) dot(c, px + j, py + k, i & 1 ? 'K' : 'g', fade - age);
    }
}

static void flash(Canvas *c, long long since, int x, int y) {
    if (since < 0 || since > 2800) return;
    int radius = (int)(since / 9);
    if (since < 300)
        for (int j = 0; j <= radius; j++)
            for (int i = -radius; i <= radius; i++) {
                int d = i * i + j * j;
                if (d <= radius * radius) dot(c, x + i, y + j, d > radius * radius * 3 / 4 ? 'o' : '*', 100);
            }
    double glow = between(since, 60, 300) * (1 - between(since, 750, 2800));
    box(c, 0, 0, c->w, c->h, 'w', (int)(100 * glow));
}

static void impact_point(const Canvas *c, int *x, int *y) {
    *x = ground(c) ? c->w * 92 / 100 : c->w - larger(12, c->scene->side / 3);
    *y = footing(c, *x - 8, 16);
}

static bool prom(Canvas *c, long long t) {
    const int mike = ground(c) ? c->w * 13 / 100 : 2, diana = mike + 30, words = diana + 23;
    const long long here = (diana + 20) * 1000LL / 15, there = here + 900, ask = there + 500;
    const long long yes = ask + 4600, joy = yes + 2800, seen = joy + 300, hit = joy + 3000;
    const long long over = hit + 600, talk = hit + 2700, leave = talk + 3000;
    int hx, hy;
    impact_point(c, &hx, &hy);
    crater(c, t - hit, hx, hy);
    falling_star(c, t, seen, hit, hx, hy);

    bool sooty = t > over, gone = t > leave;
    int away = gone ? at(t - leave, 17) : 0;
    int dx = t < here ? at(t, 15) - 20 : diana - away;
    int mx = t < there ? mike - at(there - t, 23) : mike - away;
    Rex she = {.colors = sooty ? SOOT : NULL, .left = t > there - 300, .walks = t < here || gone,
               .talks = t > yes && t < joy, .bow = true};
    Rex he = {.colors = sooty ? SOOT : "eEEe", .left = gone, .walks = t < there || gone,
              .talks = t < there || (t > ask && t < yes - 300) || (t > joy && t < hit) || (t > talk && t < leave)};
    int hop = t > joy && t < hit ? abs(wave(t - joy, 700, 4)) : 0;
    int gy = footing(c, dx, 20), my = footing(c, mx, 20) + hop;
    rex(c, she, dx, gy, t + 900);
    rex(c, he, mx, my, t);
    if (hop) box(c, mx + 15, my + 9, 1, 3, 'E', 100), box(c, mx + 17, my + 9, 1, 3, 'E', 100);
    if (t > joy) {
        int up = smaller(gy, my - hop) + 13 + frame(t, 400, 2);
        if (t < hit || (t > hit + 1800 && !gone)) stamp(c, HEART, mike + 23, up);
    }
    if (mx > -20 && t > 1200) QUOTE(c, larger(dx + 23, 0), t, 1200, there, "ESPERE, DIANA!");
    QUOTE(c, words, t, ask, yes - 300, "GOSTARIA DE IR AO", "BAILE COMIGO SEXTA?");
    QUOTE(c, words, t, yes, joy - 100, "EU ADORARIA, MIKE!");
    QUOTE(c, words, t, joy, hit, "ISSO!!!");
    QUOTE(c, words, t, talk, leave, "AINDA VAI TER BAILE?");
    flash(c, t - hit, hx, hy);
    return dx > -24 || t < leave;
}

static bool wish(Canvas *c, long long t) {
    const int left = ground(c) ? c->w * 11 / 100 : 1, friend = left + 21, words = friend + 28;
    const long long here = (friend + 26) * 1000LL / 15, look = here + 500, ask = look + 3200;
    const long long reply = ask + 2300, hit = reply + 4200, over = hit + 600, talk = hit + 2700, leave = talk + 3000;
    int hx, hy;
    impact_point(c, &hx, &hy);
    crater(c, t - hit, hx, hy);
    falling_star(c, t, look - 400, hit, hx, hy);

    bool sooty = t > over, gone = t > leave;
    int walked = t < here ? at(here - t, 15) : gone ? at(t - leave, 17) : 0;
    int x = left - walked, tx = friend - walked, y = footing(c, x, 20), ty = footing(c, tx, 26);
    /* He could not care less, until it is too late. */
    trike(c, tx, ty, (t > reply - 200 && t < hit) || t > talk, t < here || gone, sooty, t);
    if (sooty && t % 2900 > 160) box(c, t > talk ? tx + 6 : tx + 18, ty + 7, 2, 2, 'w', 100);
    rex(c, (Rex){.colors = sooty ? SOOT : "ebEd", .left = gone, .walks = t < here || gone,
                 .talks = (t > look && t < reply - 300) || (t > talk && t < leave)}, x, y, t);
    QUOTE(c, words, t, look, ask - 200, "OLHA, UMA ESTRELA", "CADENTE, JÃO!");
    QUOTE(c, words, t, ask, reply - 200, "FAZ UM PEDIDO!");
    QUOTE(c, words, t, reply, hit, "EU QUERO MAIS", "É QUE TUDO SE", "EXPLODA, MANO!");
    QUOTE(c, words, t, talk, leave, "PEDIU, LEVOU, JÃO!");
    flash(c, t - hit, hx, hy);
    return tx > -28 || t < leave;
}

/* ---- The flood ------------------------------------------------------- */

static void ark(Canvas *c, int x, int y, long long t) {
    /* Everybody on deck, two by two. */
    stamp(c, GIRAFFE, x + 3, y + 9);
    turned(c, GIRAFFE, x + 41, y + 8 + frame(t, 700, 2), true, 0);
    stamp(c, LION, x + 9, y + 9 + frame(t, 500, 2));
    stamp(c, ELEPHANT, x + 34, y + 9);
    for (int j = 0; j < 8; j++) box(c, x + 17, y + 9 + j, 17, 1, 'B', 100);
    for (int j = 0; j < 5; j++) box(c, x + 15 + j * 2, y + 17 + j, 21 - j * 4, 1, j & 1 ? 'd' : 'r', 100);
    box(c, x + 20, y + 11, 3, 4, 'k', 100);
    box(c, x + 28, y + 11, 3, 4, 'k', 100);
    dot(c, x + 21, y + 13, 'w', 100);
    dot(c, x + 29, y + 13, 'w', 100);
    for (int j = 0; j < 10; j++) {
        int in = j > 7 ? 0 : (8 - j) * (8 - j) / 7;
        box(c, x + in, y + j, 52 - 2 * in, 1, j % 3 == 2 ? 'd' : 'b', 100);
    }
}

static void water(Canvas *c, int level, long long t) {
    for (int x = 0; x < c->w; x++) {
        int top = level + (int)lround(sin(x / 5.0 + (double)t / 500) * 0.8 + sin(x / 13.0 - (double)t / 900));
        for (int y = 0; y < top; y++) {
            bool glint = noise((unsigned)(x / 4) * 31u + (unsigned)y * 977u + (unsigned)(t / 600)) % 17 == 0;
            dot(c, x, y, glint ? 'c' : 'n', y == top - 1 ? 95 : 84);
        }
        if (top > 0) dot(c, x, top, noise((unsigned)(x / 3) + (unsigned)(t / 300)) % 4 ? 'c' : 'w', 90);
    }
}

static bool flood(Canvas *c, long long t) {
    const int hill = ground(c) ? c->w * 23 / 100 : larger(23, c->scene->side / 2 + 2), low = ground(c);
    const long long risen = 7500, sails = 6000, climb = 11500, oops = 14500, today = oops + 2300;
    const long long moral = today + 3000, drown = moral + 1200, drain = moral + 6300, end = drain + 4200;
    /* Low enough to leave room for their heads. */
    const int rock = larger(11, under_digits(c) - 21), first = rock - 6;
    double sky = between(t, 0, 1800) * (1 - between(t, drain, end - 500));
    double up = between(t, 1800, risen), deep = between(t, drown, drown + 3600), out = between(t, drain, end - 700);
    int level = slide(slide(slide(-3, first, up), rock + 21, deep), -3, out);

    box(c, 0, 0, c->w, c->h, 'K', (int)(38 * sky));
    if (sky > 0.25) drizzle(c, t, (int)(c->w * sky * 2 / 3));

    /* Passes by right after they speak, however wide the window is. */
    const long long beside = today + 2000;
    int ax = t < beside ? c->w + 4 - (int)((c->w + 20 - hill) * (t - sails) / (beside - sails)) : hill - 16 - at(t - beside, 16);
    if (t > sails && ax > -56) ark(c, ax, level - 3 + wave(t, 2400, 1), t);

    /* Late, as usual. They follow it with their eyes. */
    double show = between(t, climb, climb + 1500);
    bool left = ax + 26 < hill, facing = t > climb;
    if (out < 0.3) {
        /* Whoever can hold their breath keeps going. */
        int base = slide(rock - 24, rock - 1, show);
        if (facing && deep < 1) {
            rex(c, (Rex){.colors = "eEEe", .left = left}, hill - 22, base, t + 1300);
            rex(c, (Rex){.left = left, .talks = t > oops && t < moral - 300}, hill, base, t);
        }
    }
    /* The top of a hill that used to be much taller. */
    int peak = slide(low - 14, rock, up);
    if (out > 0) peak = slide(peak, low - 14, out);
    for (int i = -45; i <= 45; i++) {
        int top = peak - larger(0, abs(i) - 20) - (int)(noise((unsigned)(i + 90) / 3) % 2);
        for (int y = 0; y < top; y++)
            dot(c, hill + i, y, top - y < 2 || noise((unsigned)((i + 90) / 3) * 57u + (unsigned)(y / 2)) % 7 == 0 ? 'g' : 'K', 100);
    }
    if (hill + 56 < c->w) stamp(c, PALM, hill + 42, peak - 13);
    if (level > -3) water(c, level, t);
    if (deep > 0.6 && t < drain + 1500)
        for (int i = 0; i < 9; i++) {
            int rise = (int)((t / 70 + i * 5) % 24);
            if (rock + 3 + rise < level) box(c, hill - 14 + i * 4 + wave(t + i * 300, 900, 1), rock + 3 + rise, 1 + i % 2, 1 + i % 2, 'w', 75);
        }
    int words = hill + 26;
    QUOTE(c, words, t, oops, today - 200, "PUTZ!!");
    QUOTE(c, words, t, today, moral - 300, "ERA HOJE...");
    QUOTE(c, low ? words : 4, t, moral, drain, "E ASSIM SE EXPLICA", "A EXTINÇÃO DOS", "DINOSSAUROS...");
    return t < end;
}

/* ---- The other Jingle Bells ------------------------------------------- */

/* One verse, close to whoever sings it if the digits leave room. */
static void verse(Canvas *c, const char *first, const char *second, int x, int y, double sung) {
    const Digits *d = c->digits;
    char line[64];
    snprintf(line, sizeof(line), *second ? "%s %s" : "%s", first, second);
    int high = larger(text_height(first), text_height(second)), head = y + 12;
    int bottom = d->top - 10 * d->scale - 4;     /* the date comes first */
    if (*second && head + high > bottom && d->x >= larger(bubble_width(first), bubble_width(second)) + 2 &&
        head + 2 * high <= c->h) {
        /* Two rows in the free column beside the digits. */
        int w = larger(bubble_width(first), bubble_width(second)), low = text_height(second);
        int left = x < c->w / 2 ? 0 : c->w - d->x + 1;
        x = larger(left, smaller(x - w / 2, left + d->x - 1 - w));
        box(c, x, head, w, low + text_height(first) - 1, 'w', 100);
        bubble(c, second, x, head);
        bubble(c, first, x, head + low - 1);
        return;
    }
    const char *s = line;
    if (*second && bubble_width(line) > c->w) s = sung < 0.5 ? first : second;
    /* The same place for all of them, with accents or without. */
    high = text_height(s);
    if (head + 9 <= bottom) y = head;
    else if (c->h - d->top >= 8) y = smaller(larger(d->top, head), c->h - high);
    else {
        /* Between both halves of the choir. */
        x = c->w / 2;
        y = ground(c) - (high > 7);
    }
    int w = bubble_width(s);
    bubble(c, s, larger(0, smaller(x - w / 2, c->w - w)), y);
}

static bool choir(Canvas *c, long long t) {
    enum { SINGERS = 6 };
    static const struct { const char *first, *second; int who; const char *const *prop; } song[] = {
        {"JINGLE BELL,", "JINGLE BELL", 0, NULL}, {"ACABOU", "O PAPEL", 1, EMPTY_ROLL},
        {"NÃO FAZ MAL,", "NÃO FAZ MAL", 2, NULL}, {"LIMPA", "COM JORNAL", 2, NEWSPAPER},
        {"O JORNAL", "TÁ CARO", 3, NEWSPAPER}, {"CARO", "PRA XUXU", 3, CHAYOTE},
        {"QUEM NÃO TEM", "DINHEIRO?", 4, NULL}, {"LIMPA COM", "SABUGO!!!", 5, COB}
    };
    /* From the middle outwards, so that nobody runs over anybody. */
    static const struct {
        int slot, starts, mouth, brim;
        const char *const *front, *const *run_a, *const *run_b, *const *hat;
        const char *swap;
    } cast[SINGERS] = {
        {2, 0, 7, 8, SINGER, RUNNER_A, RUNNER_B, SANTA_HAT, "re"},
        {3, 1, 7, 9, SINGER_GIRL, RUNNER_GIRL_A, RUNNER_GIRL_B, NULL, "sbdk"},
        {1, 2, 7, 9, SINGER, RUNNER_A, RUNNER_B, NULL, "rodB"},
        {4, 4, 6, 9, SINGER_GRANNY, RUNNER_GRANNY_A, RUNNER_GRANNY_B, NULL, ""},
        {0, 6, 7, 9, SINGER, RUNNER_A, RUNNER_B, CAP, "rcsbdk"},
        {5, 7, 7, 9, SINGER, RUNNER_A, RUNNER_B, STRAW_HAT, "rw"}
    };
    const long long opening = 2600, beat = 3000, run = 2200, ouch = opening + COUNT(song) * beat, laugh = ouch + 1700,
                    leave = laugh + 3000, over = leave + run + 900;
    const int y = ground(c);
    int now = t < opening ? -1 : (int)((t - opening) / beat), mouth_x = c->w / 2;
    bool singing = now >= 0 && now < COUNT(song);
    /* All together with room over their heads, or else around the digits. */
    bool split = c->digits->top - 10 * c->digits->scale - y < 20;
    int wide = c->w < 140 ? c->w / 2 - 20 : c->digits->x;     /* clear of the date */
    int step = split ? larger(8, smaller(13, wide / 3)) : smaller(16, (c->w - 8) / SINGERS);

    int homes[SINGERS];
    for (int i = 0; i < SINGERS; i++) {
        int slot = cast[i].slot;
        homes[i] = !split ? (c->w - 5 * step - 7) / 2 + slot * step
                 : slot < SINGERS / 2 ? 1 + slot * step : c->w - 8 - (SINGERS - 1 - slot) * step;
    }
    /* Behind everybody. */
    if (singing) music(c, homes[song[now].who] - 10, y + 1, t);

    for (int i = 0; i < SINGERS; i++) {
        int slot = cast[i].slot, home = homes[i];
        bool left = slot < SINGERS / 2;
        int away = left ? -12 : c->w + 4;
        /* The outer ones leave first. */
        long long in = opening + cast[i].starts * beat - run - 200, out = leave + (left ? slot : SINGERS - 1 - slot) * 300;
        if (t < in || t > out + run) continue;
        bool coming = t < in + run, going = t > out;
        const char *const *art = cast[i].front;
        const char *const *prop = NULL;
        int x = home, hop = 0;
        bool flip = false, mine = singing && song[now].who == i;
        if (coming || going) {
            double f = coming ? (double)(t - in) / run : 1 - (double)(t - out) / run;
            x = slide(away, home, f);
            hop = frame(t, 130, 2);
            art = frame(t, 130, 2) ? cast[i].run_a : cast[i].run_b;
            flip = left == going;
        } else if (mine) {
            hop = abs(wave(t, 1000, cast[i].hat ? 1 : 2));
        } else if (t >= laugh) {
            hop = abs(wave(t + i * 130, 500, 2));
        } else if (t < ouch) {
            x += wave(t, 2000, 1);     /* everybody to the same side */
        }
        c->swap = cast[i].swap;
        turned(c, art, x, y + hop, flip, 0);
        c->swap = NULL;
        if (cast[i].hat) turned(c, cast[i].hat, x - (cast[i].hat == STRAW_HAT), y + hop + cast[i].brim, flip, 0);

        if (!coming && !going) {
            int my = y + hop + cast[i].mouth;
            bool loud = (mine && frame(t, 220, 3)) || (t >= laugh && frame(t + i * 70, 180, 2)) || (t >= ouch && t < laugh);
            if (loud) {
                box(c, x + 2, my - 1, 3, 1, 'k', 100);
                dot(c, x + 3, my - 1, 'r', 100);
            } else {
                dot(c, x + 3, my, 'r', 100);
            }
        }
        if (mine) {
            prop = song[now].prop;
            mouth_x = x + 3;
            if (now == 6) {
                /* Nothing in there but a moth. */
                box(c, x, y + hop + 1, 2, 2, 'w', 100);
                box(c, x + 5, y + hop + 1, 2, 2, 'w', 100);
                int mx = x + 9 + wave(t, 1100, 2), my = y + 3 + (int)((t - opening) % beat / 400);
                dot(c, mx, my, 'b', 100);
                dot(c, mx - 1, my + frame(t, 140, 2), 'g', 100);
                dot(c, mx + 1, my + frame(t, 140, 2), 'g', 100);
            }
        } else if (i == 5 && t >= ouch) {
            prop = COB;                /* proud of it, all the way home */
        }
        /* In the other hand when there is no room at the edge. */
        bool other = flip || home + 13 > c->w;
        if (prop) turned(c, prop, other ? x - 5 : x + 6, y + hop + 3 + !going, other, 0);
    }

    if (singing) verse(c, song[now].first, song[now].second, mouth_x, y, (double)((t - opening) % beat) / beat);
    else if (t >= ouch && t < laugh) verse(c, "AI!!!", "", c->w / 2, y, 0);
    else if (t >= laugh && t < leave) verse(c, "KKKKKKKKKK!", "", c->w / 2, y, 0);
    return t < over;
}

bool perform_meme(Canvas *c, VisitorKind kind, long long t) {
    switch (kind) {
        case DAYDREAM: return daydream(c, t);
        case ARK: return flood(c, t);
        case PROM: return prom(c, t);
        case WISH: return wish(c, t);
        case CHOIR: return choir(c, t);
        default: return false;
    }
}
