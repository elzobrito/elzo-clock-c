#ifndef ECLOCK_STAGE_H
#define ECLOCK_STAGE_H

/* Drawing tools shared by everyone who crosses the header. */

#include "visitors.h"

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
    const char *swap;         /* pairs of colors, to dress someone else */
    unsigned turn;            /* one more on each visit of the same kind */
    const char *name;         /* whose birthday it is, may be empty */
} Canvas;

/* Rows from top to bottom, one letter per color. */
typedef const char *const Art[];

extern Art BIRD_UP, BIRD_DOWN, PERCHED, CHICK, BOY_A, BOY_B, DOG_A, DOG_B;
extern Art CAT_SLEEP, CAT_WALK_A, CAT_WALK_B, CAPYBARA_A, CAPYBARA_B, BUS_ART;

int smaller(int a, int b);
int larger(int a, int b);
bool ink(const Canvas *c, char name, ColorRgb *out);
int art_height(const char *const *art);
void turned(Canvas *c, const char *const *art, int x, int y, bool flip, int turns);
void stamp(Canvas *c, const char *const *art, int x, int y);
void dot(Canvas *c, int x, int y, char name, int alpha);
void box(Canvas *c, int x, int y, int w, int h, char name, int alpha);
int text_width(const char *s);
int text_height(const char *s);
void text(Canvas *c, const char *s, int x, int y, char name);
void plate(Canvas *c, const char *s, int x, int y, char back, char front);
int bubble_width(const char *s);
void bubble(Canvas *c, const char *s, int x, int y);
void say(Canvas *c, const char *s, int x, int y);
int at(long long t, int speed);
int frame(long long t, int ms, int count);
int wave(long long t, int period, double size);
double between(long long t, long long from, long long to);
int slide(int a, int b, double f);
unsigned noise(unsigned x);
int altitude(const Canvas *c, int tall);
/* Where the open ground starts: 0 unless the whole valley is in sight. */
int ground(const Canvas *c);
int footing(const Canvas *c, int x, int w);
void dressed(Canvas *c, const char *const *art, int x, int y, const char *swap);
int wing(const Canvas *c);
void drizzle(Canvas *c, long long t, int drops);
void confetti(Canvas *c, long long t, int from, int width, int pieces);
void music(Canvas *c, int x, int y, long long t);
void flame(Canvas *c, int x, int y, int width, int height, long long t);
void steam(Canvas *c, int x, int y, int tall, long long t);
void fumes(Canvas *c, int x, int y, int reach, long long t);

/* Each returns false once the scene is over. */
bool perform_holiday(Canvas *c, VisitorKind kind, long long t);
bool perform_daily(Canvas *c, VisitorKind kind, long long t);
bool perform_meme(Canvas *c, VisitorKind kind, long long t);

#endif /* ECLOCK_STAGE_H */
