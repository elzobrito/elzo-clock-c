#ifndef ECLOCK_APP_H
#define ECLOCK_APP_H

#include "config.h"
#include "theme.h"
#include "widgets.h"

typedef struct {
    Config config;
    Theme theme;
    WidgetRuntime widgets[ECLOCK_MAX_WIDGETS];
    int widget_count;

    /* Asks for the coordinates of the city and its weather in the background */
    WidgetRuntime locator;
    bool has_locator;
    bool has_place;
    double latitude, longitude;
    time_t weather_time;
    int forecast_cover, forecast_rain;
    double temperature;

    /* What the header is showing now */
    int cover, rain;
    long long last_ease, last_frame;
    bool stars_out;
    bool light_hour;      /* the automatic panels would be light now */
    struct Visitors *visitors;

    /* Only the sky and the clock, with one visitor after another */
    bool resting;
    long long rest_since, last_key;

    bool show_seconds;
    bool show_date;
    int size;
    char language[16];
    bool privacy_mode;

    /* Interactive prompt for ESAA or Conversation path */
    bool prompt_active;
    char prompt_target[32];
    char prompt_input[512];
    int prompt_cursor;
    char prompt_status[1024];
    bool prompt_status_is_error;
    time_t prompt_status_time;
} App;

void app_init(App *app, const Config *cfg);
void app_free(App *app);
void app_toggle_seconds(App *app);
void app_toggle_date(App *app);
void app_grow(App *app);
void app_shrink(App *app);
void app_refresh_widgets(App *app, bool force);
bool app_tick(App *app);
bool app_read_sky(App *app, const char *text);
bool app_frame_due(const App *app);
int app_frame_wait(const App *app);
void app_visit(App *app);
void app_toggle_panels(App *app);
void app_rest(App *app, bool on);
/* Any key counts as activity. True when all it did was to leave the rest mode. */
bool app_wake(App *app, int key);
void app_draw(App *app, bool full_clear);

void app_prompt_start(App *app);
void app_prompt_start_conversation(App *app);
bool app_prompt_handle_key(App *app, int key);

void app_calculate_widget_widths(int total_width, int widget_count,
                                 const WidgetRuntime *widgets, int *out_widths);

#endif /* ECLOCK_APP_H */
