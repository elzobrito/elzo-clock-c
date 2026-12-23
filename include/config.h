#ifndef ECLOCK_CONFIG_H
#define ECLOCK_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define ECLOCK_MAX_WIDGET_ARGV 16
#define ECLOCK_MAX_WIDGETS     16
#define ECLOCK_MAX_ALLOWLIST   32

/* Colors below the header. PANELS_AUTO follows the sky. */
typedef enum { PANELS_AUTO, PANELS_LIGHT, PANELS_DARK } PanelMode;

typedef struct {
    bool show_date;
    bool show_seconds;
    int size;
    char color[32];
    char language[16];
    PanelMode panels;
} ClockConfig;

typedef struct {
    bool allow_shell_command;
    char allowlist[ECLOCK_MAX_ALLOWLIST][64];
    int allowlist_count;
    bool redact_widget_output;
    bool privacy_mode;
} SecurityConfig;

typedef struct {
    char title[64];
    char *argv[ECLOCK_MAX_WIDGET_ARGV];
    int argc;
    char *command;
    uint64_t refresh_secs;
    uint64_t timeout_secs;
} WidgetConfig;

#define ECLOCK_MAX_BIRTHDAYS 8

typedef struct {
    int day, month;
    char name[40];
    bool surprise;        /* the name came with a ! */
} Birthday;

/* Place used for sunrise and sunset. Empty means 06:00 and 18:00,
 * with simulated clouds and no network access. */
typedef struct {
    char city[128];
    bool weather;
    bool animations;
    bool visitors;
    Birthday birthdays[ECLOCK_MAX_BIRTHDAYS];
    int birthday_count;
    int rest_after;       /* minutes without keys, 0 to never rest alone */
} SkyConfig;

typedef struct {
    ClockConfig clock;
    SkyConfig sky;
    SecurityConfig security;
    WidgetConfig widgets[ECLOCK_MAX_WIDGETS];
    int widget_count;
    char config_path[512];
} Config;

typedef struct {
    char esaa_root[512];
    bool has_esaa_root;
    char conv_root[512];
    bool has_conv_root;
    bool show_help;
} CliOptions;

void config_default(Config *cfg);
int config_get_path(char *out_path, size_t max_len);
int config_create_default_file(const char *path);
int config_load(Config *cfg, const char *custom_path);
void config_free(Config *cfg);

int cli_parse(int argc, char **argv, CliOptions *opts, char *err_msg, size_t err_len);
int cli_apply_esaa_root(Config *cfg, const char *root_path, char *err_msg, size_t err_len);
int cli_apply_conv_root(Config *cfg, const char *root_path, char *err_msg, size_t err_len);
const char *cli_usage(void);

int resolve_esaa_path(const char *input, char *out_canonical, size_t max_len, char *err_msg, size_t err_len);
int config_save_esaa_path(const char *config_path, const char *new_path);

int config_save_panels(const char *config_path, PanelMode mode);

int resolve_conversation_path(const char *input, char *out_canonical, size_t max_len, char *err_msg, size_t err_len);
int config_save_conversation_path(const char *config_path, const char *new_path);

#endif /* ECLOCK_CONFIG_H */
