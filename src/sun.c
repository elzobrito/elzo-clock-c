#include "sun.h"

#include <math.h>

static double rad(double degrees) { return degrees * 3.14159265358979323846 / 180; }

/* Standard sunrise equation, good to a few minutes. No network needed. */
SunTimes sun_times(double latitude, double longitude, time_t now) {
    struct tm tm;
    if (!localtime_r(&now, &tm)) return SUN_TIMES_DEFAULT;
    long second = tm.tm_hour * 3600L + tm.tm_min * 60 + tm.tm_sec;
    double midnight = (double)now - second;
    /* Days since 2000-01-01 12:00 UTC (Unix day 10957.5). */
    double day = floor((midnight + (double)tm.tm_gmtoff + 43200) / 86400) - 10957;
    double mean = day - longitude / 360;
    double m = rad(fmod(357.5291 + 0.98560028 * mean, 360));
    double center = 1.9148 * sin(m) + 0.02 * sin(2 * m) + 0.0003 * sin(3 * m);
    double lambda = m + rad(center + 180 + 102.9372);
    double transit = mean + 0.0053 * sin(m) - 0.0069 * sin(2 * lambda);
    double sin_decl = sin(lambda) * sin(rad(23.4397));
    double cos_decl = sqrt(1 - sin_decl * sin_decl);
    double lat = rad(fmax(-89, fmin(89, latitude)));
    double c = (sin(rad(-0.833)) - sin(lat) * sin_decl) / (cos(lat) * cos_decl);
    /* Between 4 and 20 hours of daylight, so polar places keep both arcs. */
    double half = acos(fmax(-cos(rad(30)), fmin(cos(rad(30)), c))) / rad(360);
    double noon = (transit + 10957.5) * 86400 - midnight;
    return (SunTimes){(int)lround(noon - half * 86400), (int)lround(noon + half * 86400)};
}

static int wrap(long second) {
    return (int)(((second % 86400) + 86400) % 86400);
}

Sky sky_at(int second, SunTimes sun) {
    const int min = 60;
    int day = wrap((long)sun.set - sun.rise);
    int t = wrap((long)second - sun.rise);
    Sky s = {.sun = t < day};
    if (s.sun) {
        int left = day - t;
        s.elapsed = t;
        s.length = day;
        if (t < 120 * min) {
            s.from = DAWN;
            s.to = DAY;
            s.mix = t < 45 * min ? 0 : (t - 45 * min) * 100 / (75 * min);
        } else {
            s.from = DAY;
            s.to = DUSK;
            s.mix = left >= 90 * min ? 0 : left < 30 * min ? 100 :
                    (90 * min - left) * 100 / (60 * min);
        }
    } else {
        int left = 86400 - t;
        s.elapsed = t - day;
        s.length = 86400 - day;
        if (left <= 60 * min) {
            s.from = NIGHT;
            s.to = DAWN;
            s.mix = (60 * min - left) * 100 / (60 * min);
        } else {
            s.from = DUSK;
            s.to = NIGHT;
            s.mix = s.elapsed >= 50 * min ? 100 : s.elapsed * 100 / (50 * min);
        }
    }
    return s;
}

/* Mean elongation plus the largest corrections, good to about an hour. */
double moon_phase(time_t now) {
    double d = (double)now / 86400 - 10957.5;
    double e = rad(fmod(297.8502 + 12.19074912 * d, 360));
    double sun = rad(fmod(357.5291 + 0.98560028 * d, 360));
    double moon = rad(fmod(134.9634 + 13.06499295 * d, 360));
    double phase = e + rad(6.289 * sin(moon) - 2.1 * sin(sun) + 1.274 * sin(2 * e - moon) +
                           0.658 * sin(2 * e) + 0.214 * sin(2 * moon) + 0.11 * sin(e));
    phase = fmod(phase / rad(360), 1);
    return phase < 0 ? phase + 1 : phase;
}
