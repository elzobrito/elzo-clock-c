#include "config.h"
#include "toml.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>

static void safe_strncpy(char *dst, const char *src, size_t dst_size) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dst_size, "%s", src);
}

static const char *const PANEL_NAMES[] = {"auto", "light", "dark"};

void config_default(Config *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));

    /* Clock */
    cfg->clock.show_date = true;
    cfg->clock.show_seconds = true;
    cfg->clock.size = 2;
    safe_strncpy(cfg->clock.color, "travessia", sizeof(cfg->clock.color));
    safe_strncpy(cfg->clock.language, "pt-BR", sizeof(cfg->clock.language));

    /* Sky */
    cfg->sky.weather = true;
    cfg->sky.animations = true;
    cfg->sky.visitors = true;

    /* Security */
    cfg->security.allow_shell_command = true;
    cfg->security.allowlist_count = 0;
    cfg->security.redact_widget_output = true;
    cfg->security.privacy_mode = false;

    /* Widgets */
    cfg->widget_count = 3;

    /* Widget 0: ESAA */
    safe_strncpy(cfg->widgets[0].title, "ESAA", sizeof(cfg->widgets[0].title));
    cfg->widgets[0].argv[0] = strdup("eclock-esaa");
    cfg->widgets[0].argc = 1;
    cfg->widgets[0].command = NULL;
    cfg->widgets[0].refresh_secs = 1;
    cfg->widgets[0].timeout_secs = 45;

    /* Widget 1: Agenda Google */
    safe_strncpy(cfg->widgets[1].title, "Agenda Google", sizeof(cfg->widgets[1].title));
    cfg->widgets[1].argv[0] = strdup("eclock-gcal");
    cfg->widgets[1].argc = 1;
    cfg->widgets[1].command = NULL;
    cfg->widgets[1].refresh_secs = 300;
    cfg->widgets[1].timeout_secs = 25;

    /* Widget 2: Conversas */
    safe_strncpy(cfg->widgets[2].title, "Conversas", sizeof(cfg->widgets[2].title));
    cfg->widgets[2].argv[0] = strdup("eclock-topics");
    cfg->widgets[2].argc = 1;
    cfg->widgets[2].command = NULL;
    cfg->widgets[2].refresh_secs = 10;
    cfg->widgets[2].timeout_secs = 10;
}

int config_get_path(char *out_path, size_t max_len) {
    if (!out_path || max_len == 0) return -1;

    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0] != '\0') {
        snprintf(out_path, max_len, "%s/elzo-clock/config.toml", xdg);
        return 0;
    }

    const char *home = getenv("HOME");
    if (!home || home[0] == '\0') {
        home = "/tmp";
    }
    snprintf(out_path, max_len, "%s/.config/elzo-clock/config.toml", home);
    return 0;
}

static int mkdir_p_0700(const char *path) {
    char tmp[512];
    safe_strncpy(tmp, path, sizeof(tmp));
    size_t len = strlen(tmp);
    if (len == 0) return 0;

    for (size_t i = 1; i < len; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            if (mkdir(tmp, 0700) != 0 && errno != EEXIST) {
                return -1;
            }
            tmp[i] = '/';
        }
    }
    if (mkdir(tmp, 0700) != 0 && errno != EEXIST) {
        return -1;
    }
    return 0;
}

static const char *DEFAULT_CONFIG_CONTENT =
    "# Configuração do elzo-clock (eclock)\n"
    "# Gerado automaticamente na primeira execução com permissões 0600.\n\n"
    "[clock]\n"
    "show_date = true\n"
    "show_seconds = true\n"
    "size = 2\n"
    "color = \"travessia\"\n"
    "language = \"pt-BR\" # pt-BR ou en\n"
    "# panels = \"auto\"   # auto, light ou dark: cores dos paineis (tecla t)\n\n"
    "# Com a cidade, o sol e o tempo no céu são reais (consulta o Open-Meteo).\n"
    "# [sky]\n"
    "# city = \"São Paulo, SP\"\n"
    "# weather = true      # false: usa a rede só para achar a cidade\n"
    "# animations = true   # false: nuvens paradas, sem chuva nem estrelas piscando\n"
    "# visitors = true     # false: sem passaros, foguetes e outras visitas\n"
    "# birthdays = [\"31/12 Nome\"]   # bolo no dia; \"31/12 Nome!\" faz festa surpresa\n"
    "# rest_after = 10     # minutos sem teclas ate o descanso de tela (tecla f)\n\n"
    "[security]\n"
    "allow_shell_command = true\n"
    "# widget_allowlist = [\"eclock-esaa\", \"eclock-gcal\", \"eclock-topics\"]\n"
    "redact_widget_output = true\n"
    "privacy_mode = false\n\n"
    "[[widgets]]\n"
    "title = \"ESAA\"\n"
    "command_argv = [\"eclock-esaa\"]\n"
    "refresh_secs = 1\n"
    "timeout_secs = 45\n\n"
    "[[widgets]]\n"
    "title = \"Agenda Google\"\n"
    "command_argv = [\"eclock-gcal\"]\n"
    "refresh_secs = 300\n"
    "timeout_secs = 25\n\n"
    "[[widgets]]\n"
    "title = \"Conversas\"\n"
    "command_argv = [\"eclock-topics\"]\n"
    "refresh_secs = 10\n"
    "timeout_secs = 10\n";

int config_create_default_file(const char *path) {
    if (!path) return -1;

    char dir[512];
    safe_strncpy(dir, path, sizeof(dir));
    char *last_slash = strrchr(dir, '/');
    if (last_slash) {
        *last_slash = '\0';
        if (mkdir_p_0700(dir) != 0) {
            return -1;
        }
    }

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        return -1;
    }
    ssize_t written = write(fd, DEFAULT_CONFIG_CONTENT, strlen(DEFAULT_CONFIG_CONTENT));
    close(fd);
    chmod(path, 0600);

    return (written > 0) ? 0 : -1;
}

int config_load(Config *cfg, const char *custom_path) {
    if (!cfg) return -1;
    config_default(cfg);

    char path[512];
    if (custom_path && custom_path[0] != '\0') {
        safe_strncpy(path, custom_path, sizeof(path));
    } else {
        if (config_get_path(path, sizeof(path)) != 0) {
            return -1;
        }
    }
    safe_strncpy(cfg->config_path, path, sizeof(cfg->config_path));

    if (access(path, F_OK) != 0) {
        /* File does not exist, create it */
        config_create_default_file(path);
        return 0;
    }

    FILE *fp = fopen(path, "r");
    if (!fp) {
        return -1;
    }

    char errbuf[256];
    toml_table_t *root = toml_parse_file(fp, errbuf, sizeof(errbuf));
    fclose(fp);

    if (!root) {
        /* Parsing error: keep defaults */
        return -1;
    }

    /* Free default widgets so we replace with parsed ones if present */
    for (int i = 0; i < cfg->widget_count; i++) {
        for (int k = 0; k < cfg->widgets[i].argc; k++) {
            free(cfg->widgets[i].argv[k]);
            cfg->widgets[i].argv[k] = NULL;
        }
        cfg->widgets[i].argc = 0;
        free(cfg->widgets[i].command);
        cfg->widgets[i].command = NULL;
    }
    cfg->widget_count = 0;

    /* Parse [clock] */
    toml_table_t *clock_tbl = toml_table_in(root, "clock");
    if (clock_tbl) {
        toml_datum_t d;
        d = toml_bool_in(clock_tbl, "show_date");
        if (d.ok) cfg->clock.show_date = d.u.b;

        d = toml_bool_in(clock_tbl, "show_seconds");
        if (d.ok) cfg->clock.show_seconds = d.u.b;

        d = toml_int_in(clock_tbl, "size");
        if (d.ok) {
            int s = (int)d.u.i;
            if (s < 1) s = 1;
            if (s > 3) s = 3;
            cfg->clock.size = s;
        }

        d = toml_string_in(clock_tbl, "color");
        if (d.ok) {
            safe_strncpy(cfg->clock.color, d.u.s, sizeof(cfg->clock.color));
            free(d.u.s);
        }

        d = toml_string_in(clock_tbl, "language");
        if (!d.ok) {
            d = toml_string_in(clock_tbl, "locale");
        }
        if (d.ok) {
            safe_strncpy(cfg->clock.language, d.u.s, sizeof(cfg->clock.language));
            free(d.u.s);
        }

        d = toml_string_in(clock_tbl, "panels");
        if (d.ok) {
            for (int i = 0; i < 3; i++)
                if (!strcmp(d.u.s, PANEL_NAMES[i])) cfg->clock.panels = (PanelMode)i;
            free(d.u.s);
        }
    }

    /* Parse [sky] */
    toml_table_t *sky_tbl = toml_table_in(root, "sky");
    if (sky_tbl) {
        toml_datum_t d = toml_string_in(sky_tbl, "city");
        if (d.ok) {
            safe_strncpy(cfg->sky.city, d.u.s, sizeof(cfg->sky.city));
            free(d.u.s);
        }
        d = toml_bool_in(sky_tbl, "weather");
        if (d.ok) cfg->sky.weather = d.u.b;
        d = toml_bool_in(sky_tbl, "animations");
        if (d.ok) cfg->sky.animations = d.u.b;
        d = toml_bool_in(sky_tbl, "visitors");
        if (d.ok) cfg->sky.visitors = d.u.b;
        d = toml_int_in(sky_tbl, "rest_after");
        if (d.ok && d.u.i >= 0 && d.u.i <= 1440) cfg->sky.rest_after = (int)d.u.i;
        /* "25/12 Name", where the name is optional. */
        toml_array_t *days = toml_array_in(sky_tbl, "birthdays");
        for (int i = 0; days && i < toml_array_nelem(days) && cfg->sky.birthday_count < ECLOCK_MAX_BIRTHDAYS; i++) {
            d = toml_string_at(days, i);
            if (!d.ok) continue;
            Birthday b = {0};
            int used = 0;
            if (sscanf(d.u.s, "%2d/%2d%n", &b.day, &b.month, &used) == 2 &&
                b.day >= 1 && b.day <= 31 && b.month >= 1 && b.month <= 12) {
                const char *name = d.u.s + used;
                safe_strncpy(b.name, name + strspn(name, " "), sizeof(b.name));
                size_t len = strlen(b.name);
                b.surprise = len && b.name[len - 1] == '!';
                if (b.surprise) b.name[len - 1] = '\0';
                cfg->sky.birthdays[cfg->sky.birthday_count++] = b;
            }
            free(d.u.s);
        }
    }

    /* Parse [security] */
    toml_table_t *sec_tbl = toml_table_in(root, "security");
    if (sec_tbl) {
        toml_datum_t d;
        d = toml_bool_in(sec_tbl, "allow_shell_command");
        if (d.ok) cfg->security.allow_shell_command = d.u.b;

        d = toml_bool_in(sec_tbl, "redact_widget_output");
        if (d.ok) cfg->security.redact_widget_output = d.u.b;

        d = toml_bool_in(sec_tbl, "privacy_mode");
        if (d.ok) cfg->security.privacy_mode = d.u.b;

        toml_array_t *allowlist_arr = toml_array_in(sec_tbl, "widget_allowlist");
        if (allowlist_arr) {
            int n = toml_array_nelem(allowlist_arr);
            for (int i = 0; i < n && cfg->security.allowlist_count < ECLOCK_MAX_ALLOWLIST; i++) {
                d = toml_string_at(allowlist_arr, i);
                if (d.ok) {
                    safe_strncpy(cfg->security.allowlist[cfg->security.allowlist_count++],
                                 d.u.s, sizeof(cfg->security.allowlist[0]));
                    free(d.u.s);
                }
            }
        }
    }

    /* Parse [[widgets]] */
    toml_array_t *widgets_arr = toml_array_in(root, "widgets");
    if (widgets_arr) {
        int n = toml_array_nelem(widgets_arr);
        for (int i = 0; i < n && cfg->widget_count < ECLOCK_MAX_WIDGETS; i++) {
            toml_table_t *w_tbl = toml_table_at(widgets_arr, i);
            if (!w_tbl) continue;

            WidgetConfig *w = &cfg->widgets[cfg->widget_count];
            memset(w, 0, sizeof(*w));
            w->refresh_secs = 300;
            w->timeout_secs = 15;

            toml_datum_t d;
            d = toml_string_in(w_tbl, "title");
            if (d.ok) {
                safe_strncpy(w->title, d.u.s, sizeof(w->title));
                free(d.u.s);
            }

            d = toml_string_in(w_tbl, "command");
            if (d.ok) {
                w->command = strdup(d.u.s);
                free(d.u.s);
            }

            d = toml_int_in(w_tbl, "refresh_secs");
            if (d.ok) {
                w->refresh_secs = (uint64_t)d.u.i;
                if (w->refresh_secs < 1) w->refresh_secs = 1;
            }

            d = toml_int_in(w_tbl, "timeout_secs");
            if (d.ok) {
                w->timeout_secs = (uint64_t)d.u.i;
                if (w->timeout_secs < 1) w->timeout_secs = 1;
            }

            toml_array_t *argv_arr = toml_array_in(w_tbl, "command_argv");
            if (argv_arr) {
                int an = toml_array_nelem(argv_arr);
                for (int a = 0; a < an && w->argc < ECLOCK_MAX_WIDGET_ARGV; a++) {
                    d = toml_string_at(argv_arr, a);
                    if (d.ok) {
                        w->argv[w->argc++] = strdup(d.u.s);
                        free(d.u.s);
                    }
                }
            }

            if (w->title[0] == '\0') {
                if (w->argc > 0 && w->argv[0]) {
                    safe_strncpy(w->title, w->argv[0], sizeof(w->title));
                } else if (w->command) {
                    safe_strncpy(w->title, w->command, sizeof(w->title));
                } else {
                    safe_strncpy(w->title, "widget", sizeof(w->title));
                }
            }

            cfg->widget_count++;
        }
    }

    toml_free(root);
    return 0;
}

void config_free(Config *cfg) {
    if (!cfg) return;
    for (int i = 0; i < cfg->widget_count; i++) {
        for (int k = 0; k < cfg->widgets[i].argc; k++) {
            free(cfg->widgets[i].argv[k]);
            cfg->widgets[i].argv[k] = NULL;
        }
        cfg->widgets[i].argc = 0;
        free(cfg->widgets[i].command);
        cfg->widgets[i].command = NULL;
    }
    cfg->widget_count = 0;
}

static void escape_toml_string(const char *src, char *dst, size_t dst_size) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 2 < dst_size; i++) {
        if (src[i] == '\\' || src[i] == '"') {
            dst[j++] = '\\';
        }
        dst[j++] = src[i];
    }
    dst[j] = '\0';
}

int resolve_esaa_path(const char *input, char *out_canonical, size_t max_len, char *err_msg, size_t err_len) {
    if (!input || input[0] == '\0') {
        if (err_msg && err_len > 0) snprintf(err_msg, err_len, "caminho não informado");
        return -1;
    }

    char expanded[1024];
    if (input[0] == '~' && (input[1] == '/' || input[1] == '\0')) {
        const char *home = getenv("HOME");
        if (!home || home[0] == '\0') {
            if (err_msg && err_len > 0) snprintf(err_msg, err_len, "variável HOME não definida para expansão de ~");
            return -1;
        }
        snprintf(expanded, sizeof(expanded), "%s%s", home, input + 1);
    } else {
        snprintf(expanded, sizeof(expanded), "%s", input);
    }

    char *canonical = realpath(expanded, NULL);
    if (!canonical) {
        if (err_msg && err_len > 0) {
            snprintf(err_msg, err_len, "não foi possível acessar %s: %s", expanded, strerror(errno));
        }
        return -1;
    }

    char check_roadmap[1024];
    snprintf(check_roadmap, sizeof(check_roadmap), "%s/.roadmap", canonical);
    struct stat st;
    if (stat(check_roadmap, &st) != 0 || !S_ISDIR(st.st_mode)) {
        if (err_msg && err_len > 0) {
            snprintf(err_msg, err_len, "%s não é um workspace ESAA: .roadmap/ não encontrado", canonical);
        }
        free(canonical);
        return -1;
    }

    if (out_canonical && max_len > 0) {
        snprintf(out_canonical, max_len, "%s", canonical);
    }
    free(canonical);
    return 0;
}

int resolve_conversation_path(const char *input, char *out_canonical, size_t max_len, char *err_msg, size_t err_len) {
    if (!input || input[0] == '\0' || strcmp(input, "default") == 0) {
        if (out_canonical && max_len > 0) {
            out_canonical[0] = '\0';
        }
        return 0;
    }

    char expanded[1024];
    if (input[0] == '~' && (input[1] == '/' || input[1] == '\0')) {
        const char *home = getenv("HOME");
        if (!home || home[0] == '\0') {
            if (err_msg && err_len > 0) snprintf(err_msg, err_len, "variável HOME não definida para expansão de ~");
            return -1;
        }
        snprintf(expanded, sizeof(expanded), "%s%s", home, input + 1);
    } else {
        snprintf(expanded, sizeof(expanded), "%s", input);
    }

    char *canonical = realpath(expanded, NULL);
    if (!canonical) {
        if (err_msg && err_len > 0) {
            snprintf(err_msg, err_len, "não foi possível acessar %s: %s", expanded, strerror(errno));
        }
        return -1;
    }

    struct stat st;
    if (stat(canonical, &st) != 0 || !S_ISDIR(st.st_mode)) {
        if (err_msg && err_len > 0) {
            snprintf(err_msg, err_len, "%s não é um diretório válido", canonical);
        }
        free(canonical);
        return -1;
    }

    /* Valid if canonical itself ends with .conversation-esaa, or contains .conversation-esaa dir or topics.json */
    bool is_valid = false;
    size_t clen = strlen(canonical);
    if (clen >= 18 && strcmp(canonical + clen - 18, ".conversation-esaa") == 0) {
        is_valid = true;
    }

    if (!is_valid) {
        char check_dir[1024];
        snprintf(check_dir, sizeof(check_dir), "%s/.conversation-esaa", canonical);
        struct stat st_check;
        if (stat(check_dir, &st_check) == 0 && S_ISDIR(st_check.st_mode)) {
            is_valid = true;
        }
    }

    if (!is_valid) {
        char check_file[1024];
        snprintf(check_file, sizeof(check_file), "%s/topics.json", canonical);
        struct stat st_check;
        if (stat(check_file, &st_check) == 0 && S_ISREG(st_check.st_mode)) {
            is_valid = true;
        }
    }

    if (!is_valid) {
        if (err_msg && err_len > 0) {
            snprintf(err_msg, err_len, "%s não é um workspace de conversas: .conversation-esaa/ ou topics.json não encontrado", canonical);
        }
        free(canonical);
        return -1;
    }

    if (out_canonical && max_len > 0) {
        snprintf(out_canonical, max_len, "%s", canonical);
    }
    free(canonical);
    return 0;
}

const char *cli_usage(void) {
    return "Uso: eclock [--path <workspace-esaa>] [--conv-path <workspace-conversas>]\n\n"
           "Opções:\n"
           "  --path <diretório>       usa esse workspace no widget ESAA nesta execução\n"
           "  --conv-path <diretório>  usa esse workspace no widget Conversas nesta execução\n"
           "  -h, --help               mostra esta ajuda";
}

int cli_parse(int argc, char **argv, CliOptions *opts, char *err_msg, size_t err_len) {
    if (!opts) return -1;
    memset(opts, 0, sizeof(*opts));

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            opts->show_help = true;
        } else if (strcmp(arg, "--path") == 0) {
            if (i + 1 >= argc) {
                if (err_msg && err_len > 0) snprintf(err_msg, err_len, "--path exige um diretório");
                return -1;
            }
            if (opts->has_esaa_root) {
                if (err_msg && err_len > 0) snprintf(err_msg, err_len, "--path foi informado mais de uma vez");
                return -1;
            }
            const char *val = argv[++i];
            if (resolve_esaa_path(val, opts->esaa_root, sizeof(opts->esaa_root), err_msg, err_len) != 0) {
                return -1;
            }
            opts->has_esaa_root = true;
        } else if (strcmp(arg, "--conv-path") == 0) {
            if (i + 1 >= argc) {
                if (err_msg && err_len > 0) snprintf(err_msg, err_len, "--conv-path exige um diretório");
                return -1;
            }
            if (opts->has_conv_root) {
                if (err_msg && err_len > 0) snprintf(err_msg, err_len, "--conv-path foi informado mais de uma vez");
                return -1;
            }
            const char *val = argv[++i];
            if (resolve_conversation_path(val, opts->conv_root, sizeof(opts->conv_root), err_msg, err_len) != 0) {
                return -1;
            }
            opts->has_conv_root = true;
        } else {
            if (err_msg && err_len > 0) snprintf(err_msg, err_len, "argumento desconhecido: %s", arg);
            return -1;
        }
    }
    return 0;
}

int cli_apply_esaa_root(Config *cfg, const char *root_path, char *err_msg, size_t err_len) {
    if (!cfg || !root_path) return -1;

    for (int i = 0; i < cfg->widget_count; i++) {
        WidgetConfig *w = &cfg->widgets[i];
        if (w->argc > 0 && w->argv[0]) {
            const char *base = strrchr(w->argv[0], '/');
            base = base ? base + 1 : w->argv[0];
            if (strcmp(base, "eclock-esaa") == 0) {
                for (int k = 1; k < w->argc; k++) {
                    free(w->argv[k]);
                    w->argv[k] = NULL;
                }
                w->argv[1] = strdup(root_path);
                w->argc = 2;
                free(w->command);
                w->command = NULL;
                return 0;
            }
        }
    }

    if (err_msg && err_len > 0) {
        snprintf(err_msg, err_len, "widget eclock-esaa não encontrado na configuração");
    }
    return -1;
}

int cli_apply_conv_root(Config *cfg, const char *root_path, char *err_msg, size_t err_len) {
    if (!cfg) return -1;

    for (int i = 0; i < cfg->widget_count; i++) {
        WidgetConfig *w = &cfg->widgets[i];
        if (w->argc > 0 && w->argv[0]) {
            const char *base = strrchr(w->argv[0], '/');
            base = base ? base + 1 : w->argv[0];
            if (strcmp(base, "eclock-topics") == 0) {
                for (int k = 1; k < w->argc; k++) {
                    free(w->argv[k]);
                    w->argv[k] = NULL;
                }
                if (root_path && root_path[0] != '\0') {
                    w->argv[1] = strdup(root_path);
                    w->argc = 2;
                } else {
                    w->argc = 1;
                }
                free(w->command);
                w->command = NULL;
                return 0;
            }
        }
    }

    if (err_msg && err_len > 0) {
        snprintf(err_msg, err_len, "widget eclock-topics não encontrado na configuração");
    }
    return -1;
}

int config_save_esaa_path(const char *config_path, const char *new_path) {
    char target_path[512];
    if (config_path && config_path[0] != '\0') {
        safe_strncpy(target_path, config_path, sizeof(target_path));
    } else {
        if (config_get_path(target_path, sizeof(target_path)) != 0) {
            return -1;
        }
    }

    if (access(target_path, F_OK) != 0) {
        if (config_create_default_file(target_path) != 0) {
            return -1;
        }
    }

    FILE *fp = fopen(target_path, "r");
    if (!fp) {
        return -1;
    }

    char **lines = NULL;
    int line_count = 0;
    int line_cap = 0;

    char *line_buf = NULL;
    size_t line_len = 0;
    ssize_t nread;
    while ((nread = getline(&line_buf, &line_len, fp)) != -1) {
        if (line_count + 1 >= line_cap) {
            line_cap = line_cap == 0 ? 64 : line_cap * 2;
            char **new_lines = realloc(lines, sizeof(char *) * line_cap);
            if (!new_lines) {
                free(line_buf);
                fclose(fp);
                for (int i = 0; i < line_count; i++) free(lines[i]);
                free(lines);
                return -1;
            }
            lines = new_lines;
        }
        lines[line_count++] = strdup(line_buf);
    }
    free(line_buf);
    fclose(fp);

    char new_cmd_line[1024];
    if (new_path && new_path[0] != '\0') {
        char escaped[512];
        escape_toml_string(new_path, escaped, sizeof(escaped));
        snprintf(new_cmd_line, sizeof(new_cmd_line), "command_argv = [\"eclock-esaa\", \"%s\"]\n", escaped);
    } else {
        snprintf(new_cmd_line, sizeof(new_cmd_line), "command_argv = [\"eclock-esaa\"]\n");
    }

    /* Locate ESAA widget block */
    int esaa_start = -1;
    int esaa_end = -1;
    for (int i = 0; i < line_count; i++) {
        const char *trimmed = lines[i];
        while (*trimmed == ' ' || *trimmed == '\t') trimmed++;
        if (strncmp(trimmed, "[[widgets]]", 11) == 0) {
            int block_start = i;
            int block_end = line_count;
            bool is_esaa = false;
            for (int j = block_start + 1; j < line_count; j++) {
                const char *jt = lines[j];
                while (*jt == ' ' || *jt == '\t') jt++;
                if (jt[0] == '[') {
                    block_end = j;
                    break;
                }
                if (strstr(lines[j], "\"ESAA\"") || strstr(lines[j], "'ESAA'") ||
                    strstr(lines[j], "\"eclock-esaa\"") || strstr(lines[j], "'eclock-esaa'")) {
                    is_esaa = true;
                }
            }
            if (is_esaa) {
                esaa_start = block_start;
                esaa_end = block_end;
                break;
            }
        }
    }

    char tmp_path[600];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%d", target_path, (int)getpid());
    int out_fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (out_fd < 0) {
        for (int i = 0; i < line_count; i++) free(lines[i]);
        free(lines);
        return -1;
    }
    FILE *out = fdopen(out_fd, "w");
    if (!out) {
        close(out_fd);
        unlink(tmp_path);
        for (int i = 0; i < line_count; i++) free(lines[i]);
        free(lines);
        return -1;
    }

    if (esaa_start >= 0) {
        bool replaced = false;
        for (int i = 0; i < line_count; i++) {
            if (i >= esaa_start && i < esaa_end) {
                const char *trimmed = lines[i];
                while (*trimmed == ' ' || *trimmed == '\t') trimmed++;
                if (strncmp(trimmed, "command_argv", 12) == 0 || strncmp(trimmed, "command", 7) == 0) {
                    if (!replaced) {
                        fputs(new_cmd_line, out);
                        replaced = true;
                    }
                    continue;
                }
            }
            fputs(lines[i], out);
            if (i == esaa_end - 1 && !replaced) {
                fputs(new_cmd_line, out);
                replaced = true;
            }
        }
    } else {
        for (int i = 0; i < line_count; i++) {
            fputs(lines[i], out);
        }
        fputs("\n[[widgets]]\n", out);
        fputs("title = \"ESAA\"\n", out);
        fputs(new_cmd_line, out);
        fputs("refresh_secs = 1\n", out);
        fputs("timeout_secs = 45\n", out);
    }

    fclose(out);
    chmod(tmp_path, 0600);

    for (int i = 0; i < line_count; i++) free(lines[i]);
    free(lines);

    if (rename(tmp_path, target_path) != 0) {
        unlink(tmp_path);
        return -1;
    }

    return 0;
}

int config_save_conversation_path(const char *config_path, const char *new_path) {
    char target_path[512];
    if (config_path && config_path[0] != '\0') {
        safe_strncpy(target_path, config_path, sizeof(target_path));
    } else {
        if (config_get_path(target_path, sizeof(target_path)) != 0) {
            return -1;
        }
    }

    if (access(target_path, F_OK) != 0) {
        if (config_create_default_file(target_path) != 0) {
            return -1;
        }
    }

    FILE *fp = fopen(target_path, "r");
    if (!fp) {
        return -1;
    }

    char **lines = NULL;
    int line_count = 0;
    int line_cap = 0;

    char *line_buf = NULL;
    size_t line_len = 0;
    ssize_t nread;
    while ((nread = getline(&line_buf, &line_len, fp)) != -1) {
        if (line_count + 1 >= line_cap) {
            line_cap = line_cap == 0 ? 64 : line_cap * 2;
            char **new_lines = realloc(lines, sizeof(char *) * line_cap);
            if (!new_lines) {
                free(line_buf);
                fclose(fp);
                for (int i = 0; i < line_count; i++) free(lines[i]);
                free(lines);
                return -1;
            }
            lines = new_lines;
        }
        lines[line_count++] = strdup(line_buf);
    }
    free(line_buf);
    fclose(fp);

    char new_cmd_line[1024];
    if (new_path && new_path[0] != '\0') {
        char escaped[512];
        escape_toml_string(new_path, escaped, sizeof(escaped));
        snprintf(new_cmd_line, sizeof(new_cmd_line), "command_argv = [\"eclock-topics\", \"%s\"]\n", escaped);
    } else {
        snprintf(new_cmd_line, sizeof(new_cmd_line), "command_argv = [\"eclock-topics\"]\n");
    }

    /* Locate Conversas/eclock-topics widget block */
    int conv_start = -1;
    int conv_end = -1;
    for (int i = 0; i < line_count; i++) {
        const char *trimmed = lines[i];
        while (*trimmed == ' ' || *trimmed == '\t') trimmed++;
        if (strncmp(trimmed, "[[widgets]]", 11) == 0) {
            int block_start = i;
            int block_end = line_count;
            bool is_conv = false;
            for (int j = block_start + 1; j < line_count; j++) {
                const char *jt = lines[j];
                while (*jt == ' ' || *jt == '\t') jt++;
                if (jt[0] == '[') {
                    block_end = j;
                    break;
                }
                if (strstr(lines[j], "\"Conversas\"") || strstr(lines[j], "'Conversas'") ||
                    strstr(lines[j], "\"eclock-topics\"") || strstr(lines[j], "'eclock-topics'")) {
                    is_conv = true;
                }
            }
            if (is_conv) {
                conv_start = block_start;
                conv_end = block_end;
                break;
            }
        }
    }

    char tmp_path[600];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%d", target_path, (int)getpid());
    int out_fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (out_fd < 0) {
        for (int i = 0; i < line_count; i++) free(lines[i]);
        free(lines);
        return -1;
    }
    FILE *out = fdopen(out_fd, "w");
    if (!out) {
        close(out_fd);
        unlink(tmp_path);
        for (int i = 0; i < line_count; i++) free(lines[i]);
        free(lines);
        return -1;
    }

    if (conv_start >= 0) {
        bool replaced = false;
        for (int i = 0; i < line_count; i++) {
            if (i >= conv_start && i < conv_end) {
                const char *trimmed = lines[i];
                while (*trimmed == ' ' || *trimmed == '\t') trimmed++;
                if (strncmp(trimmed, "command_argv", 12) == 0 || strncmp(trimmed, "command", 7) == 0) {
                    if (!replaced) {
                        fputs(new_cmd_line, out);
                        replaced = true;
                    }
                    continue;
                }
            }
            fputs(lines[i], out);
            if (i == conv_end - 1 && !replaced) {
                fputs(new_cmd_line, out);
                replaced = true;
            }
        }
    } else {
        for (int i = 0; i < line_count; i++) {
            fputs(lines[i], out);
        }
        fputs("\n[[widgets]]\n", out);
        fputs("title = \"Conversas\"\n", out);
        fputs(new_cmd_line, out);
        fputs("refresh_secs = 10\n", out);
        fputs("timeout_secs = 10\n", out);
    }

    fclose(out);
    chmod(tmp_path, 0600);

    for (int i = 0; i < line_count; i++) free(lines[i]);
    free(lines);

    if (rename(tmp_path, target_path) != 0) {
        unlink(tmp_path);
        return -1;
    }

    return 0;
}

/* Changes a single line of [clock] and keeps everything else as it is. */
int config_save_panels(const char *config_path, PanelMode mode) {
    if (!config_path || !*config_path) return -1;
    FILE *in = fopen(config_path, "r");
    if (!in) return -1;
    char tmp_path[600];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%d", config_path, (int)getpid());
    int fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    FILE *out = fd < 0 ? NULL : fdopen(fd, "w");
    if (!out) {
        if (fd >= 0) close(fd);
        fclose(in);
        return -1;
    }

    char *line = NULL;
    size_t size = 0;
    bool inside = false, saved = false;
    while (getline(&line, &size, in) != -1) {
        const char *s = line + strspn(line, " \t");
        if (*s == '[') inside = !strncmp(s, "[clock]", 7);
        size_t key = strspn(s, "abcdefghijklmnopqrstuvwxyz_");
        if (inside && key == 6 && !strncmp(s, "panels", 6)) continue;
        fputs(line, out);
        if (inside && *s == '[' && !saved) {
            if (!strchr(line, '\n')) fputc('\n', out);
            fprintf(out, "panels = \"%s\"\n", PANEL_NAMES[mode]);
            saved = true;
        }
    }
    if (!saved) fprintf(out, "\n[clock]\npanels = \"%s\"\n", PANEL_NAMES[mode]);
    free(line);
    bool ok = !ferror(in) && !ferror(out);
    fclose(in);
    if (fclose(out) != 0) ok = false;
    if (!ok || rename(tmp_path, config_path) != 0) {
        unlink(tmp_path);
        return -1;
    }
    return 0;
}
