#ifndef ECLOCK_VISITORS_H
#define ECLOCK_VISITORS_H

#include "config.h"
#include "scene.h"

#include <stdbool.h>
#include <time.h>

/* Everything that may cross the header, one at a time. */
typedef enum {
    FLOCK, PLANE, BALLOON, BATS, FIREFLIES, BANNER, VULTURE, ABDUCTION, RETURN,
    CAPYBARA, KITE, UMBRELLA, CAT, HERO, PIGEON, TOUCAN, SACI, CARAMELO, JUNINA,
    WITCH, SANTA, ALIEN, DRAGON, ASTRONAUT, ROCKET, TURTLE, OWL,
    /* Holidays and other dates */
    FIREWORKS, HAMMOCK, BUS, CARNIVAL, REHEARSAL, EASTER, TOOTH, DAY_OFF, CARPET,
    STEAM_TRAIN, CRY, TRAMPOLINE, CANDLES, MARSHAL, CAPOEIRA, BEACH_SANTA,
    VALENTINES, MOTHERS, FATHERS, PRANK, PROGRAMMERS,
    /* Everyday life */
    EGG_CAR, GAS_TRUCK, DELIVERY, LATE_BUS, DRILL, SLIPPER, PARASOL, ROACH, BARBECUE,
    CHEESE_BREAD, CLOTHESLINE, MONDAY, BUG, DUCK, DEPLOY, KEYBOARD,
    MUNDIAL, PAMONHA, FOOTBALL, SHOPPING, VACUUM, SIGNAL, JOGGER, ICE_CREAM, MOSQUITO,
    SOFA, QUEUE, CHAPOLIN, WEDNESDAY, BIRTHDAY,
    SURPRISE, RESCUE,
    /* Memes */
    DAYDREAM, ARK, PROM, WISH,
    FRIED_EGG, CHIMNEY, CHOIR,
    VISITOR_KINDS, NOBODY = -1
} VisitorKind;

/* Where the digits are, in half cells from the bottom. */
typedef struct {
    int x, step, top, scale;
} Digits;

/* What makes each visitor more or less likely right now. */
typedef struct {
    int hour, weekday, month, day;   /* as in struct tm */
    int year;                        /* full, such as 2027 */
    bool birthday, surprise;
    bool night, dusk, full_moon;
    int rain, heat;
    bool stuck;                      /* an ESAA task open for hours */
} Omens;

typedef struct Visitors Visitors;

Visitors *visitors_new(void);
void visitors_free(Visitors *v);
void visitors_birthdays(Visitors *v, const Birthday *list, int count);
/* Seconds the digits should be behind, for as long as the joke lasts. */
int visitors_lag(const Visitors *v, long long ms);

/* Reads the ESAA panel. Another finished task means another launch. */
void visitors_watch(Visitors *v, const char *panel);
/* One after another, in no order but without repeating, while resting. */
void visitors_hurry(Visitors *v, bool on, long long ms);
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
