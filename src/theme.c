#include "theme.h"
#include <string.h>
#include <strings.h>

static inline ColorRgb rgb(uint8_t r, uint8_t g, uint8_t b) {
    ColorRgb c = {r, g, b};
    return c;
}

static Theme theme_travessia(void) {
    return (Theme){
        .name = "Travessia",
        .clock = {202, 247, 225},
        .clock_border = {154, 159, 199},
        .date = {248, 239, 230},
        .brand_bg = {202, 247, 225},
        .brand_fg = {17, 21, 34},
        .subtitle = {163, 174, 198},
        .widget_title = {255, 189, 133},
        .widget_border = {57, 66, 90},
        .widget_body = {224, 230, 244},
        .accent_a = {131, 215, 255},
        .accent_b = {194, 171, 255},
        .accent_ok = {126, 230, 182},
        .accent_today = {255, 136, 140},
        .footer_key = {202, 247, 225},
        .footer = {185, 194, 218},
        .header_border = {29, 35, 54}
    };
}

/* Keep the original public constructor for existing callers. */
Theme theme_akita(void) {
    return theme_travessia();
}

static Theme theme_simple(const char *name, ColorRgb primary, ColorRgb accent) {
    Theme t = theme_travessia();
    strcpy(t.name, name);
    t.clock = t.brand_bg = t.footer_key = primary;
    t.widget_title = accent;
    return t;
}

Theme theme_named(const char *name) {
    if (!name || !*name || !strcasecmp(name, "travessia") ||
        /* Names used by earlier versions. */
        !strcasecmp(name, "serra-lunar") || !strcasecmp(name, "akita"))
        return theme_travessia();
    if (strcasecmp(name, "cyan") == 0) {
        return theme_simple("cyan", rgb(104, 234, 244), rgb(255, 222, 140));
    }
    if (strcasecmp(name, "green") == 0) {
        return theme_simple("green", rgb(142, 240, 152), rgb(255, 222, 140));
    }
    if (strcasecmp(name, "magenta") == 0 || strcasecmp(name, "pink") == 0) {
        return theme_simple("magenta", rgb(248, 158, 233), rgb(104, 234, 244));
    }
    if (strcasecmp(name, "yellow") == 0) {
        return theme_simple("yellow", rgb(255, 222, 140), rgb(248, 158, 233));
    }
    if (strcasecmp(name, "blue") == 0) {
        return theme_simple("blue", rgb(127, 178, 255), rgb(255, 222, 140));
    }
    if (strcasecmp(name, "white") == 0) {
        return theme_simple("white", rgb(240, 240, 240), rgb(255, 222, 140));
    }
    return theme_travessia();
}
