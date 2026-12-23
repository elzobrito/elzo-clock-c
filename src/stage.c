#include "stage.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ---- Canvas ---------------------------------------------------------- */

int smaller(int a, int b) { return a < b ? a : b; }
int larger(int a, int b) { return a > b ? a : b; }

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
bool ink(const Canvas *c, char name, ColorRgb *out) {
    static const struct { char name; ColorRgb color; } inks[] = {
        {'k', {30, 30, 38}},    {'K', {82, 86, 100}},   {'g', {150, 156, 168}},
        {'w', {246, 246, 242}}, {'r', {216, 54, 50}},   {'o', {240, 138, 42}},
        {'y', {250, 208, 66}},  {'b', {146, 92, 56}},   {'d', {92, 56, 38}},
        {'B', {214, 152, 84}},  {'p', {242, 158, 168}}, {'s', {238, 190, 150}},
        {'n', {54, 98, 184}},   {'c', {134, 214, 238}}, {'e', {96, 184, 88}},
        {'E', {44, 118, 66}},   {'m', {134, 78, 176}}
    };
    for (const char *s = c->swap; s && *s; s += 2)
        if (*s == name) { name = s[1]; break; }
    if (name == '*') { *out = (ColorRgb){255, 238, 150}; return true; }
    if (name == '!') { *out = (ColorRgb){255, 64, 52}; return true; }
    if (name == 'S') { *out = c->outline; return true; }
    for (int i = 0; i < COUNT(inks); i++)
        if (inks[i].name == name) { *out = shaded(c, inks[i].color); return true; }
    return false;
}

static int art_width(const char *const *art) {
    int w = 0;
    for (; *art; art++) w = larger(w, (int)strlen(*art));
    return w;
}

int art_height(const char *const *art) {
    int h = 0;
    while (art[h]) h++;
    return h;
}

/* (x, y) is the lower left corner. Quarter turns are clockwise. */
void turned(Canvas *c, const char *const *art, int x, int y, bool flip, int turns) {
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

void stamp(Canvas *c, const char *const *art, int x, int y) {
    turned(c, art, x, y, false, 0);
}

void dot(Canvas *c, int x, int y, char name, int alpha) {
    ColorRgb color;
    if (ink(c, name, &color)) put(c, x, y, color, alpha);
}

void box(Canvas *c, int x, int y, int w, int h, char name, int alpha) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) dot(c, x + i, y + j, name, alpha);
}

/* Three by five letters, one octal digit per row. */
static const char *letter(unsigned ch) {
    static const char *const alphabet[] = {
        "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227",
        "11152", "55655", "44447", "57755", "65555", "75557", "65644", "25563", "65655",
        "34216", "72222", "55557", "55552", "55775", "55255", "55222", "71247"
    };
    static const char *const digits[] = {
        "25552", "26227", "61247", "61216", "55711", "74616", "34652", "71122", "25252", "25316"
    };
    if (ch >= 'A' && ch <= 'Z') return alphabet[ch - 'A'];
    if (ch >= '0' && ch <= '9') return digits[ch - '0'];
    switch (ch) {
        case '?': return "61202";
        case '!': return "22202";
        case ',': return "00022";
        case '.': return "00002";
        case ':': return "02020";
        case '-': return "00700";
        case '\'': return "22000";
        case '(': return "12221";
        case ')': return "42224";
        default: return "00000";
    }
}

/* Next letter in upper case, with its accent, of the Portuguese alphabet. */
static unsigned spell(const char **s, char *accent) {
    static const struct { const char *base, *accents; } latin = {
        "AAAAAA.CEEEEIIII.NOOOOO..UUUUY", "`'^~:o.,`'^:`'^:.~`'^~:..`'^:'"
    };
    const unsigned char *p = (const unsigned char *)*s;
    unsigned ch = *p++;
    *accent = 0;
    if (ch >= 0xc0) {
        ch &= ch < 0xe0 ? 31 : 15;
        while ((*p & 0xc0) == 0x80) ch = ch << 6 | (*p++ & 63);
        if (ch >= 0xe0 && ch <= 0xfd) ch -= 32;
        if (ch >= 0xc0 && ch <= 0xdd && latin.base[ch - 0xc0] != '.') {
            *accent = latin.accents[ch - 0xc0];
            ch = (unsigned char)latin.base[ch - 0xc0];
        } else {
            ch = '?';
        }
    }
    *s = (const char *)p;
    return ch >= 'a' && ch <= 'z' ? ch - 32 : ch;
}

int text_width(const char *s) {
    int n = 0;
    for (char accent; *s; n++) spell(&s, &accent);
    return 4 * n - 1;
}

/* Accents need two more rows than plain words. */
int text_height(const char *s) {
    for (char accent; *s;) {
        spell(&s, &accent);
        if (accent && accent != ',') return 9;
    }
    return 7;
}

void text(Canvas *c, const char *s, int x, int y, char name) {
    /* Words never read backwards, even when the scene does. */
    bool mirror = c->mirror;
    if (mirror) x = c->w - x - text_width(s);
    c->mirror = false;
    for (; *s; x += 4) {
        char accent;
        const char *rows = letter(spell(&s, &accent));
        for (int r = 0; r < 5; r++)
            for (int i = 0; i < 3; i++)
                if ((rows[r] - '0') >> (2 - i) & 1) dot(c, x + i, y + 4 - r, name, 100);
        switch (accent) {
            case '\'': dot(c, x + 1, y + 6, name, 100); dot(c, x + 2, y + 7, name, 100); break;
            case '`': dot(c, x + 1, y + 6, name, 100); dot(c, x, y + 7, name, 100); break;
            case '^': dot(c, x, y + 6, name, 100); dot(c, x + 1, y + 7, name, 100);
                      dot(c, x + 2, y + 6, name, 100); break;
            case '~': box(c, x, y + 6, 3, 1, name, 100); break;
            case ':': dot(c, x, y + 6, name, 100); dot(c, x + 2, y + 6, name, 100); break;
            case ',': dot(c, x + 1, y - 1, name, 100); break;
            default: break;
        }
    }
    c->mirror = mirror;
}

void plate(Canvas *c, const char *s, int x, int y, char back, char front) {
    /* Beside whoever talks, not down in the valley. */
    y = larger(y, ground(c));
    box(c, x, y, text_width(s) + 4, text_height(s), back, 100);
    text(c, s, x + 2, y + 1, front);
}

int bubble_width(const char *s) { return text_width(s) + 4; }

void bubble(Canvas *c, const char *s, int x, int y) {
    /* Beside whoever talks, not down in the valley. */
    y = larger(y, ground(c));
    int w = bubble_width(s), h = text_height(s);
    box(c, x + 1, y, w - 2, h, 'w', 100);
    box(c, x, y + 1, w, h - 2, 'w', 100);
    text(c, s, x + 2, y + 1, 'k');
}

/* Behind whoever speaks, where the digits do not cover the words. */
void say(Canvas *c, const char *s, int x, int y) {
    int middle = c->digits->top - 5 * c->digits->scale;
    if (y < middle) y = larger(0, smaller(y, middle - 5 * c->digits->scale - text_height(s)));
    bubble(c, s, x - bubble_width(s) - 2, y);
    dot(c, x - 2, y + 3, 'w', 100);
}

/* ---- Movement -------------------------------------------------------- */

int at(long long t, int speed) { return (int)(t * speed / 1000); }
int frame(long long t, int ms, int count) { return (int)(t / ms % count); }
int wave(long long t, int period, double size) {
    return (int)lround(size * sin(2 * 3.14159265358979323846 * (double)(t % period) / period));
}
double between(long long t, long long from, long long to) {
    if (t <= from) return 0;
    if (t >= to) return 1;
    double f = (double)(t - from) / (double)(to - from);
    return f * f * (3 - 2 * f);
}
int slide(int a, int b, double f) { return a + (int)lround((b - a) * f); }

unsigned noise(unsigned x) {
    x = (x ^ x >> 16) * 0x45d9f3bu;
    x = (x ^ x >> 16) * 0x45d9f3bu;
    return x ^ x >> 16;
}

/* The free strip above the digits. Taller drawings reach down behind them. */
int altitude(const Canvas *c, int tall) {
    int high = larger(0, c->h - tall), low = smaller(c->digits->top, high);
    return low + (int)(c->seed / 7 % (unsigned)(high - low + 1));
}

/* Highest point of the closest ridge under a walker. */
int ground(const Canvas *c) { return c->scene->base; }

int footing(const Canvas *c, int x, int w) {
    int top = 0;
    for (int i = 1; i < w - 1; i++) {
        int px = c->mirror ? c->w - 1 - x - i : x + i;
        if (px >= 0 && px < c->w) top = larger(top, scene_floor(c->scene, px));
    }
    return top;
}

/* ---- Props that several scenes share --------------------------------- */

void dressed(Canvas *c, const char *const *art, int x, int y, const char *swap) {
    c->swap = swap;
    stamp(c, art, x, y);
    c->swap = NULL;
}

int wing(const Canvas *c) { return larger(12, smaller(c->scene->side / 2, 34)); }

void drizzle(Canvas *c, long long t, int drops) {
    for (int i = 0; i < drops; i++) {
        unsigned own = noise((unsigned)i + 900u);
        int x = (int)(own % (unsigned)c->w);
        int y = c->h - 1 - (int)((t / 28 + own / 97) % (unsigned)c->h);
        dot(c, x, y, 'c', 55);
        dot(c, x, y + 1, 'c', 35);
    }
}

void confetti(Canvas *c, long long t, int from, int width, int pieces) {
    for (int i = 0; i < pieces; i++) {
        unsigned own = noise((unsigned)i + 77u);
        int fall = (int)(t / (55 + own % 45)) - (int)(own / 53 % 60);
        if (fall < 0) continue;
        int x = from + (int)(own / 11 % (unsigned)width) + wave(t + own % 900, 1100, 1);
        dot(c, x, c->h - 1 - fall % (c->h + 6), "ryenmo"[i % 6], 100);
    }
}

void music(Canvas *c, int x, int y, long long t) {
    static Art note = {".SS", ".S.", "SS.", NULL};
    for (int i = 0; i < 2; i++) {
        int up = (int)((t / 130 + i * 6) % 12);
        stamp(c, note, x + i * 5 + wave(t + i * 400, 1300, 1), y + up);
    }
}

void flame(Canvas *c, int x, int y, int width, int height, long long t) {
    for (int i = 0; i < width; i++) {
        int middle = smaller(i, width - 1 - i);
        int tall = smaller(height, 1 + middle) + (int)(noise((unsigned)i * 7u + (unsigned)(t / 110)) % (unsigned)(height / 2 + 1));
        for (int j = 0; j < tall; j++) dot(c, x + i, y + j, j < tall / 3 ? '*' : j < tall * 2 / 3 ? 'o' : '!', 100);
    }
}

void steam(Canvas *c, int x, int y, int tall, long long t) {
    for (int j = 0; j < tall; j++)
        dot(c, x + wave(t + j * 170, 1300, 1), y + j, 'w', 80 - j * 60 / tall);
}

void fumes(Canvas *c, int x, int y, int reach, long long t) {
    for (int i = 0; i < 6; i++) {
        int age = (int)((t / 70 + i * reach / 6) % reach), size = 1 + age * 3 / reach;
        for (int j = -size; j <= size; j++)
            for (int k = -size; k <= size; k++)
                if (j * j + k * k <= size * size)
                    dot(c, x - age + k, y + age * 2 / 3 + j, (j + k) & 1 ? 'g' : 'w', 75 - age * 60 / reach);
    }
}
