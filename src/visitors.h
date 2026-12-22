#ifndef ECLOCK_VISITORS_H
#define ECLOCK_VISITORS_H

#include "scene.h"

#include <stdbool.h>
#include <time.h>

/* Everything that may cross the header, one at a time. */
typedef enum {
    FLOCK, PLANE, BALLOON, BATS, FIREFLIES, BANNER, VULTURE, ABDUCTION, RETURN,
    CAPYBARA, KITE, UMBRELLA, CAT, HERO, PIGEON, TOUCAN, SACI, CARAMELO, JUNINA,
    WITCH, SANTA, ALIEN, DRAGON, ASTRONAUT, ROCKET, TURTLE, OWL,
    VISITOR_KINDS, NOBODY = -1
} VisitorKind;

/* Where the digits are, in half cells from the bottom. */
typedef struct {
    int x, step, top, scale;
} Digits;

/* What makes each visitor more or less likely right now. */
typedef struct {
    int hour, weekday, month, day;   /* as in struct tm */
    bool night, dusk, full_moon;
    int rain;
    bool stuck;                      /* an ESAA task open for hours */
} Omens;

typedef struct Visitors Visitors;

Visitors *visitors_new(void);
void visitors_free(Visitors *v);

/* Reads the ESAA panel. Another finished task means another launch. */
void visitors_watch(Visitors *v, const char *panel);
/* Shows the next one of the list right away. */
void visitors_call(Visitors *v, long long ms);
void visitors_start(Visitors *v, VisitorKind kind, long long ms, unsigned seed);
VisitorKind visitors_current(const Visitors *v);
/* Milliseconds between frames, or 0 while nobody is around. */
int visitors_interval(const Visitors *v);

bool visitors_fit(int cols, int height);
int visitor_weight(VisitorKind kind, const Omens *o);
/* Draws the current visitor, if any, and leaves it in the scene. */
void visitors_update(Visitors *v, Scene *s, const Digits *d, const struct tm *now,
                     long long ms, bool spontaneous);

#endif /* ECLOCK_VISITORS_H */
