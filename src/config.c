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

void config_default(Config *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));

    /* Clock */
    cfg->clock.show_date = true;
    cfg->clock.show_seconds = true;
    cfg->clock.size = 2;
    safe_strncpy(cfg->clock.color, "akita", sizeof(cfg->clock.color));
    safe_strncpy(cfg->clock.language, "pt-BR", sizeof(cfg->clock.language));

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
    cfg->widgets[0].timeout_secs = 20;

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
    "color = \"akita\"\n"
    "language = \"pt-BR\" # pt-BR ou en\n\n"
    "[security]\n"
    "allow_shell_command = true\n"
    "# widget_allowlist = [\"eclock-esaa\", \"eclock-gcal\", \"eclock-topics\"]\n"
    "redact_widget_output = true\n"
    "privacy_mode = false\n\n"
    "[[widgets]]\n"
    "title = \"ESAA\"\n"
    "command_argv = [\"eclock-esaa\"]\n"
    "refresh_secs = 1\n"
    "timeout_secs = 20\n\n"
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

const char *cli_usage(void) {
    return "Uso: eclock [--path <workspace-esaa>]\n\n"
           "Opções:\n"
           "  --path <diretório>  usa esse workspace no widget ESAA nesta execução\n"
           "  -h, --help          mostra esta ajuda";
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
            char *canonical = realpath(val, NULL);
            if (!canonical) {
                if (err_msg && err_len > 0) {
                    snprintf(err_msg, err_len, "não foi possível acessar %s: %s", val, strerror(errno));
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
            snprintf(opts->esaa_root, sizeof(opts->esaa_root), "%s", canonical);
            free(canonical);
            opts->has_esaa_root = true;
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

