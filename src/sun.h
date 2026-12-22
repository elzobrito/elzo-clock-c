#ifndef ECLOCK_SUN_H
#define ECLOCK_SUN_H

#include <time.h>
#include <stdbool.h>

/* Seconds after local midnight. May fall outside 0..86399 when the
 * computer's time zone does not match the place. */
typedef struct {
    int rise, set;
} SunTimes;

typedef enum { NIGHT, DAWN, DAY, DUSK } SkyPhase;

/* The sky fades from one phase to the next. mix is the percentage of "to". */
typedef struct {
    SkyPhase from, to;
    int mix;
    bool sun;             /* which body is up */
    int elapsed, length;  /* progress of its arc, in seconds */
    int gray;             /* percent of overcast */
} Sky;

/* Used until a place is known. */
#define SUN_TIMES_DEFAULT ((SunTimes){6 * 3600, 18 * 3600})

SunTimes sun_times(double latitude, double longitude, time_t now);
Sky sky_at(int second, SunTimes sun);

/* 0 new, 0.25 first quarter, 0.5 full, 0.75 last quarter. */
double moon_phase(time_t now);

#endif /* ECLOCK_SUN_H */
