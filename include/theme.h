#ifndef ECLOCK_THEME_H
#define ECLOCK_THEME_H

#include <stdint.h>

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ColorRgb;

typedef struct {
    char name[32];
    ColorRgb clock;
    ColorRgb clock_border;
    ColorRgb date;
    ColorRgb brand_bg;
    ColorRgb brand_fg;
    ColorRgb subtitle;
    ColorRgb widget_title;
    ColorRgb widget_border;
    ColorRgb widget_body;
    ColorRgb accent_a;
    ColorRgb accent_b;
    ColorRgb accent_ok;
    ColorRgb accent_today;
    ColorRgb footer_key;
    ColorRgb footer;
    ColorRgb header_border;
} Theme;

Theme theme_named(const char *name);
Theme theme_akita(void);

#endif /* ECLOCK_THEME_H */
