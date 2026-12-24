#ifndef ECLOCK_SCENE_H
#define ECLOCK_SCENE_H

#include "sun.h"
#include "theme.h"

#define ECLOCK_CLOUDS 10

/* What the sky should show, whether forecast or simulated. */
typedef struct {
    int cover;            /* percent of the sky under clouds */
    int rain;             /* percent, 0 when dry */
    int heat;             /* degrees Celsius, 0 when unknown */
    double moon;          /* 0 new, 0.25 first quarter, 0.5 full */
    bool south;           /* mirrors the lit side of the moon */
    bool animate;
    long long ms;         /* milliseconds since the epoch */
} Weather;

typedef struct {
    int x, y, w, h;       /* left column and flat base, in half cells */
    int opacity;
} Cloud;

/* One half cell of something passing by, over the sky. */
typedef struct {
    ColorRgb color;
    uint8_t alpha;        /* percent, 0 where there is nothing */
    bool front;           /* also over the mountains */
} ScenePixel;

/* Everything needed to know the color behind any point of the header. */
typedef struct {
    Sky sky;
    Weather weather;
    int cols, height, side;
    int base, shore;           /* ground that the panels usually hide, and the
                                * margin where the mountains slope down */
    bool land, sun, disk, rays;
    int x, y;                  /* center: column, half cells from the bottom */
    int strength;              /* percent; veiled behind light digits */
    int stars;                 /* percent visible */
    ColorRgb light, ground[4], cloud[2];
    Cloud clouds[ECLOCK_CLOUDS];
    int meteor;                /* head position along its path, or -1 */
    int meteor_x, meteor_y, meteor_dir;
    const ScenePixel *visitors;  /* cols by twice the height, or NULL */
} Scene;

ColorRgb mix(ColorRgb a, ColorRgb b, int percent);
ColorRgb sky_color(Sky sky, int row, int height);
double luminance(ColorRgb c);
double contrast(ColorRgb a, ColorRgb b);
ColorRgb readable(ColorRgb color, const ColorRgb *behind, int count, bool light, double target);
bool same_color(ColorRgb a, ColorRgb b);
Theme sky_theme(Theme base, Sky sky);

int simulated_cover(long long second);
int star_share(Sky sky);
/* Position of the shooting star's head, or -1 while there is none. */
int meteor_step(long long ms, unsigned *seed);

/* base uncovers that many half cells of ground below the mountains. */
Scene scene_for(Sky sky, bool sun, Weather weather, int cols, int height,
                int clock_width, const Theme *t, int base);
/* Height of the closest ridge, where someone could walk. */
int scene_floor(const Scene *s, int x);
/* The cabin of the valley: its left column, or -1 while panels hide it. */
#define ECLOCK_CABIN_FOOT 5
extern const char *const scene_cabin_art[];
int scene_cabin(const Scene *s);
/* Without the falling rain, which would flicker behind text. */
ColorRgb scene_pixel(const Scene *s, int x, int y);
void draw_sky(const Scene *s, const Theme *t);

#endif /* ECLOCK_SCENE_H */
