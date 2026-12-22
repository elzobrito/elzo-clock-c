#include "scene.h"
#include "display.h"
#include "terminal.h"

#include <math.h>
#include <stddef.h>

static int smaller(int a, int b) { return a < b ? a : b; }

ColorRgb mix(ColorRgb a, ColorRgb b, int percent) {
    return (ColorRgb){(a.r * percent + b.r * (100 - percent)) / 100,
                      (a.g * percent + b.g * (100 - percent)) / 100,
                      (a.b * percent + b.b * (100 - percent)) / 100};
}

static ColorRgb phase_color(SkyPhase phase, int row, int height) {
    int level = 100 * row / height;
    int glow = level * level / 100;
    switch (phase) {
        case DAWN: return (ColorRgb){187 + level * 2 / 3, 163 + glow / 2, 206 - level / 2};
        case DAY:  return (ColorRgb){112 + level, 191 + level / 2, 238 + level / 10};
        case DUSK: return (ColorRgb){67 + glow * 17 / 10, 28 + glow, 77 + glow / 4};
        case NIGHT: break;
    }
    return (ColorRgb){16 + glow, 20 + glow / 2, 39 + glow};
}

ColorRgb sky_color(Sky sky, int row, int height) {
    ColorRgb c = mix(phase_color(sky.to, row, height), phase_color(sky.from, row, height), sky.mix);
    if (!sky.gray) return c;
    /* An overcast sky loses color first and then some light. */
    uint8_t g = (uint8_t)((c.r * 3 + c.g * 6 + c.b) / 10);
    c = mix((ColorRgb){g, g, (uint8_t)smaller(255, g + 8)}, c, sky.gray * 7 / 10);
    return mix((ColorRgb){0, 0, 0}, c, sky.gray * 18 / 100);
}

/* WCAG relative luminance and contrast. */
double luminance(ColorRgb c) {
    double v[] = {c.r / 255.0, c.g / 255.0, c.b / 255.0};
    for (int i = 0; i < 3; i++)
        v[i] = v[i] <= 0.04045 ? v[i] / 12.92 : pow((v[i] + 0.055) / 1.055, 2.4);
    return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}

double contrast(ColorRgb a, ColorRgb b) {
    double x = luminance(a), y = luminance(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

/* Push a color towards black or white only as far as it needs to stand out
 * from everything behind it. In clear weather, outside the transitions,
 * this changes nothing. */
ColorRgb readable(ColorRgb color, const ColorRgb *behind, int count, bool light, double target) {
    ColorRgb limit = light ? (ColorRgb){255, 255, 255} : (ColorRgb){0, 0, 0};
    ColorRgb c = color;
    for (int i = 5; i <= 105; i += 5) {
        double worst = target;
        for (int k = 0; k < count; k++) worst = fmin(worst, contrast(c, behind[k]));
        if (worst >= target || i > 100) break;
        c = mix(limit, color, i);
    }
    return c;
}

static bool light_text(SkyPhase phase) { return phase == NIGHT || phase == DUSK; }

/* The sky always fades, but text cannot go through the middle of a
 * light/dark change. There, switch once the other palette reads better. */
Theme sky_theme(Theme base, Sky sky) {
    Theme a = phase_palette(base, sky.from), b = phase_palette(base, sky.to);
    if (light_text(sky.from) != light_text(sky.to)) {
        ColorRgb middle = sky_color(sky, 1, 2);
        return contrast(b.clock, middle) > contrast(a.clock, middle) ? b : a;
    }
    const size_t first = offsetof(Theme, clock);
    const size_t last = offsetof(Theme, header_border) + sizeof(ColorRgb);
    unsigned char *to = (unsigned char *)&a;
    const unsigned char *from = (const unsigned char *)&b;
    for (size_t i = first; i < last; i++)
        to[i] = (unsigned char)((from[i] * sky.mix + to[i] * (100 - sky.mix)) / 100);
    return a;
}

/* Heights in half cells. Each ridge descends into a central valley,
 * leaving an uninterrupted background behind the clock. */
static int ridge(int x, int span, const int *peaks, int height) {
    int pos = x * 1000 / span;
    int i = pos / 100, f = pos % 100;
    int h = peaks[i] * (100 - f) + peaks[i + 1] * f;
    return h * height / 10000;
}

static int terrain(int x, int cols, int height, int y, int side, bool floor_only) {
    static const int back[]  = {65, 78, 55, 86, 58, 39, 54, 36, 45, 18, 0};
    static const int front[] = {56, 39, 53, 35, 25, 36, 26, 13, 17, 10, 0};
    static const int near[]  = {30, 25, 18, 21, 14, 9, 12, 7, 3, 2, 0};
    int span = smaller(cols * 43 / 100, side + cols / 6);
    bool right = x >= cols / 2;
    if (right) x = cols - 1 - x;
    if (x >= span) return 0;

    int depth = smaller(height, 26);
    if (x >= side - 5) {
        /* Taper the mountains well before the outer digits. */
        int limit = (span - x) * depth / (span - side + 6);
        depth = smaller(depth, limit);
    }
    int base = ridge(x, span, near, depth);
    if (y < base) return 3;
    if (floor_only) return 0;
    /* Small clusters of firs on the closest ridge. */
    if (height >= 14 && span >= 35 && x < smaller(span / 2, side - 5)) {
        int center = (x / 7) * 7 + 3;
        static const int fir[] = {0, 0, 1, 0, 1, 2, 1, 2, 3, 1, 2, 3, 0, 0};
        int h = 7 + ((center / 7) * 3 + (right ? 5 : 0)) % 7;
        int dy = ridge(center, span, near, depth) + h - y;
        if (dy >= 0 && dy <= h && abs(center - x) <= fir[dy]) return 3;
    }
    if (y < ridge(x, span, front, depth)) return 2;
    if (right) x = (x + x * x / span) / 2;
    return y < ridge(x, span, back, depth) ? 1 : 0;
}

static unsigned hash(unsigned x) {
    x ^= x >> 16;
    x *= 0x45d9f3bu;
    x ^= x >> 16;
    x *= 0x45d9f3bu;
    return x ^ x >> 16;
}

/* Drifts between a clear and a partly cloudy sky, with no state to keep. */
int simulated_cover(long long second) {
    const long long slot = 2 * 3600;
    int a = (int)(hash((unsigned)(second / slot)) % 90) - 25;
    int b = (int)(hash((unsigned)(second / slot + 1)) % 90) - 25;
    double f = (double)(second % slot) / slot;
    f = f * f * (3 - 2 * f);
    int cover = (int)((a < 0 ? 0 : a) * (1 - f) + (b < 0 ? 0 : b) * f);
    return cover;
}

int star_share(Sky sky) {
    return (sky.from == NIGHT ? 100 - sky.mix : 0) + (sky.to == NIGHT ? sky.mix : 0);
}

/* One per quarter of an hour, at an unpredictable moment. */
int meteor_step(long long ms, unsigned *seed) {
    const long long slot = 15 * 60 * 1000;
    *seed = hash((unsigned)(ms / slot) ^ 0x5eedu);
    long long t = ms % slot - (long long)(*seed % (unsigned)(slot - 2000));
    return t >= 0 && t < 1300 ? (int)(t / 30) : -1;
}

static void place_clouds(Scene *s) {
    static const ColorRgb tones[][2] = {   /* lit top, shaded base */
        [NIGHT] = {{49, 53, 86}, {38, 42, 71}},
        [DAWN] = {{251, 222, 208}, {226, 178, 184}},
        [DAY] = {{250, 253, 255}, {217, 231, 240}},
        [DUSK] = {{139, 70, 98}, {105, 50, 88}}
    };
    int heavy = s->sky.gray / 2 + s->weather.rain / 4;
    for (int i = 0; i < 2; i++) {
        ColorRgb c = mix(tones[s->sky.to][i], tones[s->sky.from][i], s->sky.mix);
        uint8_t g = (uint8_t)((c.r * 3 + c.g * 6 + c.b) / 10 * 3 / 4);
        s->cloud[i] = mix((ColorRgb){g, g, (uint8_t)(g + g / 16)}, c, heavy);
    }
    if (s->height < 8) return;
    long long second = s->weather.animate ? s->weather.ms / 1000 : 0;
    for (int i = 0; i < ECLOCK_CLOUDS; i++) {
        Cloud *c = &s->clouds[i];
        unsigned seed = hash(77u + (unsigned)i);
        int from = 4 + i * 9;
        c->opacity = s->weather.cover <= from ? 0 : smaller(94, (s->weather.cover - from) * 10);
        c->w = smaller(24 + (int)(seed % 26), s->cols / 4 + 2);
        c->h = smaller(6 + (int)(seed / 26 % 5), s->height / 2);
        int low = s->height * 9 / 10, span = 2 * s->height - c->h - 1 - low;
        c->y = low + (int)(seed / 130 % (unsigned)(span > 0 ? span : 1));
        /* Leave on the left and come back on the right. */
        int loop = s->cols + c->w + 4;
        long long moved = second / (10 + (int)(seed / 7 % 7)) - i * 618LL * loop / 1000;
        c->x = loop - 1 - (int)((moved % loop + loop) % loop) - c->w;
    }
}

/* Puffs of different sizes over a flat base. */
static int cloud_tone(const Cloud *c, int x, int y) {
    x -= c->x;
    y -= c->y;
    if (x < 0 || x >= c->w || y < 0 || y >= c->h) return -1;
    static const int puffs[][3] = {{16, 16, 45}, {39, 23, 100}, {64, 20, 78}, {85, 15, 40}};
    for (int i = 0; i < 4; i++) {
        long dx = 100L * x - (long)puffs[i][0] * c->w, rx = (long)puffs[i][1] * c->w;
        long dy = 100L * y, ry = (long)puffs[i][2] * c->h;
        double px = (double)dx / rx, py = (double)dy / ry;
        if (px * px + py * py < 1) return y * 3 < c->h ? 1 : 0;
    }
    return -1;
}

Scene scene_for(Sky sky, bool sun, Weather weather, int cols, int height,
                int clock_width, const Theme *t) {
    /* Far, middle and near ridges for each phase. */
    static const ColorRgb ground[][3] = {
        [NIGHT] = {{87, 84, 149}, {47, 53, 98}, {17, 21, 34}},
        [DAWN] = {{174, 116, 132}, {119, 81, 113}, {72, 53, 83}},
        [DAY] = {{94, 155, 178}, {42, 110, 130}, {16, 62, 72}},
        [DUSK] = {{131, 83, 121}, {72, 54, 96}, {46, 23, 44}}
    };
    Scene s = {.sky = sky, .weather = weather, .cols = cols, .height = height,
               .zoom = 1, .rows = height, .columns = cols,
               .side = (cols - clock_width) / 2 - 2, .sun = sun, .meteor = -1};
    for (int i = 0; i < 3; i++) {
        ColorRgb c = mix(ground[sky.to][i], ground[sky.from][i], sky.mix);
        uint8_t g = (uint8_t)((c.r * 3 + c.g * 6 + c.b) / 10);
        s.ground[i + 1] = mix((ColorRgb){g, g, g}, c, sky.gray * 4 / 10);
    }
    s.light = sun ? (ColorRgb){255, 222, 104} : (ColorRgb){250, 241, 216};
    s.land = height >= 8 && s.side >= 8;
    s.disk = height >= 17 && cols >= 80;

    /* Start hidden behind the outer mountains, including the sun's rays. */
    int radius = s.disk ? 6 : 0;
    int low = s.land ? smaller(height, 26) * 3 / 5 - radius - (sun ? 4 : 1) : 0;
    sky_path(sky.elapsed, sky.length, cols, radius + 2, low, 2 * height - radius - 2, &s.x, &s.y);
    /* Rays alone over the ridge would look like stray pixels. */
    s.rays = sun && (!s.land || s.y >= low + radius + 4);

    s.strength = 100;
    if (luminance(t->clock) > luminance(sky_color(sky, height / 2, height))) {
        int gap = abs(s.x - cols / 2) - clock_width / 2 - radius;
        s.strength = gap <= 0 ? 48 : smaller(100, 48 + 4 * gap);
    }
    /* Only a pale spot remains visible through an overcast sky. */
    s.strength = s.strength * (100 - sky.gray * 4 / 5) / 100;
    if (sky.gray > 40) s.rays = false;
    place_clouds(&s);

    s.stars = star_share(sky) * (100 - sky.gray) / 100;
    unsigned seed;
    if (weather.animate && s.stars >= 80 && height >= 8 && cols >= 40)
        s.meteor = meteor_step(weather.ms, &seed);
    if (s.meteor >= 0) {
        /* Start near the top, from either margin towards the center. */
        s.meteor_dir = seed >> 8 & 1 ? 1 : -1;
        int start = 3 + (int)(seed >> 9) % (cols / 5 + 1);
        s.meteor_x = s.meteor_dir > 0 ? start : cols - 1 - start;
        s.meteor_y = 2 * height - 5 - (int)(seed >> 20) % (height / 3);
    }
    return s;
}

Scene scene_zoomed(Sky sky, bool sun, Weather weather, int cols, int height,
                   int clock_width, const Theme *t, int zoom) {
    Scene s = scene_for(sky, sun, weather, (cols + zoom - 1) / zoom, (height + zoom - 1) / zoom,
                        clock_width / zoom, t);
    s.zoom = zoom;
    s.rows = height;
    s.columns = cols;
    return s;
}

/* The lit part ends at an ellipse that sweeps across the disk. */
static ColorRgb moon_pixel(const Scene *s, int dx, int dy, ColorRgb sky) {
    static const int spots[][2] = {{-2, 2}, {-1, 2}, {-2, 1}, {2, -1}, {1, -2}, {2, -2}, {1, 3}, {-3, -2}};
    double phase = s->weather.moon;
    double cosine = cos(2 * 3.14159265358979323846 * phase);
    /* Half a pixel wider, so a thin crescent has no gaps. */
    double edge = cosine * sqrt(30.0 - dy * dy) - fmin(0.5, 6 * (1 - cosine) / 2);
    int side = s->weather.south ? -dx : dx;
    bool lit = phase < 0.5 ? side > edge : -side > edge;
    ColorRgb c = s->light;
    for (size_t i = 0; i < sizeof(spots)/sizeof(spots[0]); i++)
        if (spots[i][0] == dx && spots[i][1] == dy) c = (ColorRgb){222, 210, 188};
    /* Earthshine keeps the rest of the disk barely visible. */
    return mix(c, sky, lit ? s->strength : 9);
}

int scene_floor(const Scene *s, int x) {
    int y = 0;
    while (s->land && y < 26 && terrain(x, s->cols, s->height, y, s->side, true)) y++;
    return y;
}

static ColorRgb backdrop(const Scene *s, int x, int y, int row, bool *land) {
    int ground = s->land && y < 26 ? terrain(x, s->cols, s->height, y, s->side, false) : 0;
    *land = ground;
    if (ground) return s->ground[ground];
    ColorRgb sky = sky_color(s->sky, row, s->rows), c = sky;
    if (s->meteor >= 0) {
        int behind = s->meteor - (x - s->meteor_x) * s->meteor_dir;
        int along = s->meteor - behind;
        if (behind >= 0 && behind < 12 && along >= 0 && y == s->meteor_y - along / 4)
            c = mix((ColorRgb){255, 255, 240}, sky, (100 - behind * 8) * (43 - s->meteor / 2) / 43);
    }
    if (s->disk) {
        int dx = x - s->x, dy = y - s->y, d = dx * dx + dy * dy;
        if (s->sun) {
            bool ray = s->rays && d >= 32 && d <= 38 && (!dx || !dy || abs(dx) == abs(dy));
            if (d <= 19 || ray) c = mix(s->light, sky, s->strength);
        } else if (d <= 30) c = moon_pixel(s, dx, dy, sky);
    }
    for (int i = 0; i < ECLOCK_CLOUDS; i++) {
        const Cloud *cloud = &s->clouds[i];
        if (!cloud->opacity) continue;
        int tone = cloud_tone(cloud, x, y);
        if (tone >= 0) c = mix(s->cloud[tone], c, cloud->opacity);
    }
    return c;
}

ColorRgb scene_pixel(const Scene *s, int x, int y) {
    bool land;
    int row = s->rows - y / 2;   /* the gradient stays smooth */
    x /= s->zoom;
    y /= s->zoom;
    ColorRgb c = backdrop(s, x, y, row, &land);
    if (!s->visitors || x < 0 || x >= s->cols || y < 0 || y >= 2 * s->height) return c;
    const ScenePixel *p = &s->visitors[y * s->cols + x];
    return p->alpha && (p->front || !land) ? mix(p->color, c, p->alpha) : c;
}

/* Falling streaks, two half cells tall, each column with its own pace. */
static ColorRgb rain_over(const Scene *s, int x, int y, ColorRgb c) {
    if (!s->weather.rain || !s->weather.animate) return c;
    x /= s->zoom;
    y /= s->zoom;
    unsigned seed = hash((unsigned)x + 9000u);
    if ((int)(seed % 100) >= 4 + s->weather.rain * 36 / 100) return c;
    int loop = 2 * s->height + 6;
    int fallen = (int)((s->weather.ms / (30 + seed / 100 % 12) + seed % 997) % loop);
    int d = y - (2 * s->height + 2 - fallen);
    if (d < 0 || d > 1) return c;
    return mix(luminance(c) > 0.25 ? (ColorRgb){52, 88, 122} : (ColorRgb){168, 192, 224}, c, 50);
}

bool same_color(ColorRgb a, ColorRgb b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

static const char *body_symbol(const Scene *s) {
    if (s->sun) return "☀";
    int eighth = (int)(s->weather.moon * 8 + 0.5) % 8;
    if (s->weather.south) eighth = (8 - eighth) % 8;
    static const char *symbols[] = {"○", "☽", "◑", "●", "●", "●", "◐", "☾"};
    return symbols[eighth];
}

void draw_sky(const Scene *s, const Theme *t) {
    int side = s->side * s->zoom;
    for (int r = 1; r <= s->rows; r++) {
        ColorRgb sky = sky_color(s->sky, r, s->rows);
        int y = 2 * (s->rows - r);
        terminal_move_to(r, 1);
        for (int x = 0; x < s->columns; x++) {
            /* Each terminal row holds two vertical pixels. */
            ColorRgb top = rain_over(s, x, y + 1, scene_pixel(s, x, y + 1));
            ColorRgb bottom = rain_over(s, x, y, scene_pixel(s, x, y));
            unsigned star = (unsigned)x * 2654435761u ^ (unsigned)r * 2246822519u;
            terminal_set_bg(top);
            if (!same_color(top, bottom)) {
                terminal_set_fg(bottom);
                terminal_write("▄");
            } else if (s->stars && same_color(top, sky) && r > 2 &&
                       (x < side || x >= s->columns - side) && star % 39 == 0) {
                /* Stars come out along with the night. Each blinks at its own pace. */
                unsigned pace = 6 + star / 39 % 17;
                bool dim = s->weather.animate && (s->weather.ms / 1000 + star / 7 % pace) % pace == 0;
                terminal_set_fg(mix(star % 5 ? t->clock_border : t->date, sky, dim ? s->stars * 3 / 10 : s->stars));
                terminal_write(star % 5 ? "·" : "✦");
            } else {
                terminal_write(" ");
            }
        }
    }
    /* Compact layouts have no room for the disk. A symbol follows the same arc. */
    int row = s->height - s->y / 2;
    if (s->disk || s->height < 8 || s->cols < 20 || row < 1 || row > s->height) return;
    ColorRgb sky = sky_color(s->sky, row, s->height);
    if (!same_color(scene_pixel(s, s->x, s->y), sky)) return;
    terminal_set_bg(sky);
    terminal_set_fg(s->light);
    terminal_move_to(row, s->x + 1);
    terminal_write(body_symbol(s));
}
