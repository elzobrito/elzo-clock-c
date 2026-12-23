#include "test_harness.h"
#include "config.h"
#include "app.h"
#include "terminal.h"
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

void test_parses_valid_config(void) {
    Config cfg;
    int ret = config_load(&cfg, "/home/elzobrito/desenvolvimento/elzo-clock/config.example.toml");
    TEST_ASSERT(ret == 0, "must parse config.example.toml");
    TEST_ASSERT(cfg.clock.show_date == true, "show_date must be true");
    TEST_ASSERT(cfg.clock.show_seconds == true, "show_seconds must be true");
    TEST_ASSERT_INT_EQ(cfg.clock.size, 2, "size must be 2");
    TEST_ASSERT_STR_EQ(cfg.clock.color, "akita", "legacy setting is preserved");
    Theme legacy = theme_named(cfg.clock.color);
    TEST_ASSERT_STR_EQ(legacy.name, "Travessia", "legacy theme uses the new name");
    legacy = theme_named("serra-lunar");
    TEST_ASSERT_STR_EQ(legacy.name, "Travessia", "previous name still works");
    TEST_ASSERT(cfg.widget_count == 3, "widget_count must be 3");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].title, "ESAA", "widget 0 title must be ESAA");
    config_free(&cfg);
}

void test_restricted_perms(void) {
    char test_path[] = "/tmp/elzo_test_config_perms/config.toml";
    unlink(test_path);
    rmdir("/tmp/elzo_test_config_perms");

    int ret = config_create_default_file(test_path);
    TEST_ASSERT(ret == 0, "create default file must succeed");

    struct stat st;
    stat(test_path, &st);
    TEST_ASSERT((st.st_mode & 0777) == 0600, "file mode must be 0600");

    stat("/tmp/elzo_test_config_perms", &st);
    TEST_ASSERT((st.st_mode & 0777) == 0700, "dir mode must be 0700");

    Config cfg;
    config_default(&cfg);
    TEST_ASSERT_STR_EQ(cfg.clock.color, "travessia", "in-memory theme default");
    config_free(&cfg);
    TEST_ASSERT_INT_EQ(config_load(&cfg, test_path), 0, "load generated config");
    TEST_ASSERT_STR_EQ(cfg.clock.color, "travessia", "new config theme");
    Theme theme = theme_named(cfg.clock.color);
    TEST_ASSERT_STR_EQ(theme.name, "Travessia", "new default display name");
    config_free(&cfg);

    unlink(test_path);
    rmdir("/tmp/elzo_test_config_perms");
}

void test_cli_options_parse_and_validate(void) {
    CliOptions opts;
    char err[256];

    char *argv_help[] = {"eclock", "--help"};
    int r1 = cli_parse(2, argv_help, &opts, err, sizeof(err));
    TEST_ASSERT(r1 == 0, "cli_parse --help must succeed");
    TEST_ASSERT(opts.show_help, "show_help must be true");

    char *argv_unknown[] = {"eclock", "--invalid"};
    int r2 = cli_parse(2, argv_unknown, &opts, err, sizeof(err));
    TEST_ASSERT(r2 != 0, "cli_parse unknown must fail");

    char *argv_missing_path[] = {"eclock", "--path"};
    int r3 = cli_parse(2, argv_missing_path, &opts, err, sizeof(err));
    TEST_ASSERT(r3 != 0, "cli_parse missing path value must fail");

    char *argv_valid_path[] = {"eclock", "--path", "/home/elzobrito/desenvolvimento/elzo-clock-c"};
    int r4 = cli_parse(3, argv_valid_path, &opts, err, sizeof(err));
    TEST_ASSERT(r4 == 0, "cli_parse valid esaa path must succeed");
    TEST_ASSERT(opts.has_esaa_root, "has_esaa_root must be true");
    TEST_ASSERT(strstr(opts.esaa_root, "elzo-clock-c") != NULL, "esaa_root must contain path");
}

void test_resolve_esaa_path(void) {
    char out[1024];
    char err[256];

    int r0 = resolve_esaa_path(NULL, out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r0 != 0, "resolve_esaa_path NULL must fail");

    int r1 = resolve_esaa_path("", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r1 != 0, "resolve_esaa_path empty must fail");

    int r2 = resolve_esaa_path("/path/that/does/not/exist_12345", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r2 != 0, "resolve_esaa_path non-existent must fail");

    int r3 = resolve_esaa_path("/tmp", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r3 != 0, "resolve_esaa_path /tmp without .roadmap must fail");

    int r4 = resolve_esaa_path("/home/elzobrito/desenvolvimento/elzo-clock-c", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r4 == 0, "resolve_esaa_path valid workspace must succeed");
    TEST_ASSERT(strstr(out, "elzo-clock-c") != NULL, "out must contain canonical path");
}

void test_config_save_esaa_path(void) {
    char test_cfg[] = "/tmp/elzo_test_save_cfg.toml";
    unlink(test_cfg);

    int ret = config_create_default_file(test_cfg);
    TEST_ASSERT(ret == 0, "create default file must succeed");

    const char *new_ws = "/home/elzobrito/desenvolvimento/elzo-clock-c";
    int r_save = config_save_esaa_path(test_cfg, new_ws);
    TEST_ASSERT(r_save == 0, "config_save_esaa_path must succeed");

    struct stat st;
    stat(test_cfg, &st);
    TEST_ASSERT((st.st_mode & 0777) == 0600, "file mode must remain 0600");

    Config cfg;
    int r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed on modified file");
    TEST_ASSERT(cfg.widget_count >= 1, "must have at least 1 widget");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].title, "ESAA", "widget 0 title must be ESAA");
    TEST_ASSERT_INT_EQ(cfg.widgets[0].argc, 2, "widget 0 argc must be 2");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[0], "eclock-esaa", "argv[0] must be eclock-esaa");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[1], new_ws, "argv[1] must match new path");
    config_free(&cfg);

    const char *another_ws = "/home/elzobrito/desenvolvimento/elzo-clock";
    r_save = config_save_esaa_path(test_cfg, another_ws);
    TEST_ASSERT(r_save == 0, "config_save_esaa_path 2nd update must succeed");

    r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed");
    TEST_ASSERT_INT_EQ(cfg.widgets[0].argc, 2, "widget 0 argc must be 2");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[1], another_ws, "argv[1] must match second path");
    config_free(&cfg);

    unlink(test_cfg);
}

void test_app_prompt_interaction(void) {
    char test_cfg[] = "/tmp/elzo_test_prompt_cfg.toml";
    unlink(test_cfg);
    config_create_default_file(test_cfg);

    Config cfg;
    config_load(&cfg, test_cfg);

    App app;
    app_init(&app, &cfg);

    TEST_ASSERT(!app.prompt_active, "prompt initially inactive");

    /* Start prompt */
    app_prompt_start(&app);
    TEST_ASSERT(app.prompt_active, "prompt active after app_prompt_start");

    /* Cancel with ESC */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    TEST_ASSERT(!app.prompt_active, "prompt canceled after ESC");

    /* Start prompt again and type an invalid path */
    app_prompt_start(&app);
    const char *invalid = "/tmp/non_existent_folder_abc";
    for (size_t i = 0; i < strlen(invalid); i++) {
        app_prompt_handle_key(&app, invalid[i]);
    }
    TEST_ASSERT_STR_EQ(app.prompt_input, invalid, "input buffer matches typed string");

    /* Test backspace */
    app_prompt_handle_key(&app, 127);
    TEST_ASSERT_INT_EQ(strlen(app.prompt_input), strlen(invalid) - 1, "backspace removed 1 char");

    /* Submit invalid path with Enter */
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(app.prompt_active, "prompt still active on error");
    TEST_ASSERT(app.prompt_status_is_error, "status is error");
    TEST_ASSERT(strstr(app.prompt_status, "Erro:") != NULL, "status contains error message");

    /* Clear and type valid workspace path */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    app_prompt_start(&app);

    const char *valid = "/home/elzobrito/desenvolvimento/elzo-clock-c";
    for (size_t i = 0; i < strlen(valid); i++) {
        app_prompt_handle_key(&app, valid[i]);
    }
    /* Submit valid path */
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(!app.prompt_active, "prompt deactivated on success");
    TEST_ASSERT(!app.prompt_status_is_error, "status is success");
    TEST_ASSERT(strstr(app.prompt_status, "Workspace salvo") != NULL, "status confirms save");

    /* Check runtime widget was updated */
    TEST_ASSERT_INT_EQ(app.widgets[0].argc, 2, "runtime widget argc is 2");
    TEST_ASSERT_STR_EQ(app.widgets[0].argv[1], valid, "runtime widget argv[1] is valid workspace");

    /* Check config file on disk was also updated */
    Config verify_cfg;
    config_load(&verify_cfg, test_cfg);
    TEST_ASSERT_INT_EQ(verify_cfg.widgets[0].argc, 2, "disk config widget argc is 2");
    TEST_ASSERT_STR_EQ(verify_cfg.widgets[0].argv[1], valid, "disk config widget argv[1] is valid workspace");
    config_free(&verify_cfg);

    app_free(&app);
    config_free(&cfg);
    unlink(test_cfg);
}

void test_resolve_conversation_path(void) {
    char out[1024];
    char err[256];

    /* NULL, empty, or 'default' means reset/clear to default */
    int r0 = resolve_conversation_path(NULL, out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r0 == 0, "resolve_conversation_path NULL must succeed (reset)");
    TEST_ASSERT_STR_EQ(out, "", "out must be empty on NULL");

    int r1 = resolve_conversation_path("", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r1 == 0, "resolve_conversation_path empty must succeed (reset)");
    TEST_ASSERT_STR_EQ(out, "", "out must be empty on empty string");

    int r1b = resolve_conversation_path("default", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r1b == 0, "resolve_conversation_path 'default' must succeed (reset)");
    TEST_ASSERT_STR_EQ(out, "", "out must be empty on 'default'");

    int r2 = resolve_conversation_path("/path/that/does/not/exist_12345", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r2 != 0, "resolve_conversation_path non-existent must fail");

    int r3 = resolve_conversation_path("/tmp", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r3 != 0, "resolve_conversation_path /tmp without .conversation-esaa must fail");

    const char *valid_root = "/home/elzobrito/desenvolvimento/conversation-esaa";
    int r4 = resolve_conversation_path(valid_root, out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r4 == 0, "resolve_conversation_path valid workspace must succeed");
    TEST_ASSERT(strstr(out, "conversation-esaa") != NULL, "out must contain canonical path");

    const char *valid_dot = "/home/elzobrito/desenvolvimento/conversation-esaa/.conversation-esaa";
    int r5 = resolve_conversation_path(valid_dot, out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r5 == 0, "resolve_conversation_path direct .conversation-esaa path must succeed");
}

void test_config_save_conversation_path(void) {
    char test_cfg[] = "/tmp/elzo_test_conv_cfg.toml";
    unlink(test_cfg);

    int ret = config_create_default_file(test_cfg);
    TEST_ASSERT(ret == 0, "create default file must succeed");

    const char *new_ws = "/home/elzobrito/desenvolvimento/conversation-esaa";
    int r_save = config_save_conversation_path(test_cfg, new_ws);
    TEST_ASSERT(r_save == 0, "config_save_conversation_path must succeed");

    struct stat st;
    stat(test_cfg, &st);
    TEST_ASSERT((st.st_mode & 0777) == 0600, "file mode must remain 0600");

    Config cfg;
    int r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed on modified file");

    /* Find Conversas widget */
    int conv_idx = -1;
    for (int i = 0; i < cfg.widget_count; i++) {
        if (strcmp(cfg.widgets[i].title, "Conversas") == 0) {
            conv_idx = i;
            break;
        }
    }
    TEST_ASSERT(conv_idx >= 0, "Conversas widget must be found");
    TEST_ASSERT_INT_EQ(cfg.widgets[conv_idx].argc, 2, "Conversas widget argc must be 2");
    TEST_ASSERT_STR_EQ(cfg.widgets[conv_idx].argv[0], "eclock-topics", "argv[0] must be eclock-topics");
    TEST_ASSERT_STR_EQ(cfg.widgets[conv_idx].argv[1], new_ws, "argv[1] must match new path");
    config_free(&cfg);

    /* Test Delete / Reset by saving NULL */
    r_save = config_save_conversation_path(test_cfg, NULL);
    TEST_ASSERT(r_save == 0, "config_save_conversation_path reset NULL must succeed");

    r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed after reset");
    TEST_ASSERT_INT_EQ(cfg.widgets[conv_idx].argc, 1, "Conversas widget argc must be 1 after reset");
    TEST_ASSERT_STR_EQ(cfg.widgets[conv_idx].argv[0], "eclock-topics", "argv[0] still eclock-topics");
    config_free(&cfg);

    unlink(test_cfg);
}

void test_cli_options_conv_path(void) {
    CliOptions opts;
    char err[256];

    char *argv_valid[] = {"eclock", "--conv-path", "/home/elzobrito/desenvolvimento/conversation-esaa"};
    int r0 = cli_parse(3, argv_valid, &opts, err, sizeof(err));
    TEST_ASSERT(r0 == 0, "cli_parse --conv-path must succeed");
    TEST_ASSERT(opts.has_conv_root, "has_conv_root must be true");
    TEST_ASSERT(strstr(opts.conv_root, "conversation-esaa") != NULL, "conv_root must contain path");

    char *argv_both[] = {"eclock", "--path", "/home/elzobrito/desenvolvimento/elzo-clock-c",
                                   "--conv-path", "/home/elzobrito/desenvolvimento/conversation-esaa"};
    int r1 = cli_parse(5, argv_both, &opts, err, sizeof(err));
    TEST_ASSERT(r1 == 0, "cli_parse both --path and --conv-path must succeed");
    TEST_ASSERT(opts.has_esaa_root, "has_esaa_root must be true");
    TEST_ASSERT(opts.has_conv_root, "has_conv_root must be true");

    char *argv_inv[] = {"eclock", "--conv-path", "/tmp"};
    int r2 = cli_parse(3, argv_inv, &opts, err, sizeof(err));
    TEST_ASSERT(r2 != 0, "cli_parse --conv-path /tmp must fail");

    char *argv_missing[] = {"eclock", "--conv-path"};
    int r3 = cli_parse(2, argv_missing, &opts, err, sizeof(err));
    TEST_ASSERT(r3 != 0, "cli_parse --conv-path missing arg must fail");
}

void test_app_prompt_conversation_interaction(void) {
    char test_cfg[] = "/tmp/elzo_test_prompt_conv_cfg.toml";
    unlink(test_cfg);
    config_create_default_file(test_cfg);

    Config cfg;
    config_load(&cfg, test_cfg);

    App app;
    app_init(&app, &cfg);

    TEST_ASSERT(!app.prompt_active, "prompt initially inactive");

    /* Start conversation prompt */
    app_prompt_start_conversation(&app);
    TEST_ASSERT(app.prompt_active, "prompt active after app_prompt_start_conversation");
    TEST_ASSERT_STR_EQ(app.prompt_target, "conversation", "prompt_target is conversation");

    /* Cancel with ESC */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    TEST_ASSERT(!app.prompt_active, "prompt canceled after ESC");

    /* Start prompt again and type invalid path */
    app_prompt_start_conversation(&app);
    const char *invalid = "/tmp/non_existent_folder_conv";
    for (size_t i = 0; i < strlen(invalid); i++) {
        app_prompt_handle_key(&app, invalid[i]);
    }
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(app.prompt_active, "prompt still active on error");
    TEST_ASSERT(app.prompt_status_is_error, "status is error");
    TEST_ASSERT(strstr(app.prompt_status, "Erro:") != NULL, "status contains error message");

    /* Cancel, restart, and type valid conversation path */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    app_prompt_start_conversation(&app);

    const char *valid = "/home/elzobrito/desenvolvimento/conversation-esaa";
    for (size_t i = 0; i < strlen(valid); i++) {
        app_prompt_handle_key(&app, valid[i]);
    }
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(!app.prompt_active, "prompt deactivated on success");
    TEST_ASSERT(!app.prompt_status_is_error, "status is success");
    TEST_ASSERT(strstr(app.prompt_status, "Conversas salvas") != NULL, "status confirms save");

    /* Check runtime widget was updated */
    int conv_runtime_idx = -1;
    for (int i = 0; i < app.widget_count; i++) {
        const char *base = strrchr(app.widgets[i].argv[0], '/');
        base = base ? base + 1 : app.widgets[i].argv[0];
        if (strcmp(base, "eclock-topics") == 0) {
            conv_runtime_idx = i;
            break;
        }
    }
    TEST_ASSERT(conv_runtime_idx >= 0, "runtime Conversas widget found");
    TEST_ASSERT_INT_EQ(app.widgets[conv_runtime_idx].argc, 2, "runtime widget argc is 2");
    TEST_ASSERT_STR_EQ(app.widgets[conv_runtime_idx].argv[1], valid, "runtime widget argv[1] is valid workspace");

    /* Now test reset (Delete) by starting prompt and clearing input then pressing Enter */
    app_prompt_start_conversation(&app);
    while (app.prompt_cursor > 0) {
        app_prompt_handle_key(&app, 127);
    }
    TEST_ASSERT_STR_EQ(app.prompt_input, "", "input buffer is cleared");
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(!app.prompt_active, "prompt deactivated on reset");
    TEST_ASSERT(!app.prompt_status_is_error, "status is success on reset");
    TEST_ASSERT(strstr(app.prompt_status, "resetado para padrão") != NULL, "status confirms reset");
    TEST_ASSERT_INT_EQ(app.widgets[conv_runtime_idx].argc, 1, "runtime widget reset to argc 1");

    app_free(&app);
    config_free(&cfg);
    unlink(test_cfg);
}

void test_terminal_escape_sequences_not_esc(void) {
    int saved_stdin = dup(STDIN_FILENO);
    int pfd[2];
    TEST_ASSERT(pipe(pfd) == 0, "pipe creation succeeds");

    dup2(pfd[0], STDIN_FILENO);
    close(pfd[0]);

    /* Test 1: Up arrow sequence \033[A (simulating mouse wheel up) */
    const char *s1 = "\033[A";
    ssize_t w1 = write(pfd[1], s1, strlen(s1));
    (void)w1;
    int k1 = terminal_poll_key(50);
    TEST_ASSERT(k1 == ECLOCK_KEY_UP, "scroll up / up arrow must return ECLOCK_KEY_UP");
    TEST_ASSERT(k1 != ECLOCK_KEY_ESC, "must not return ECLOCK_KEY_ESC");

    /* Test 2: Down arrow sequence \033[B (simulating mouse wheel down) */
    const char *s2 = "\033[B";
    ssize_t w2 = write(pfd[1], s2, strlen(s2));
    (void)w2;
    int k2 = terminal_poll_key(50);
    TEST_ASSERT(k2 == ECLOCK_KEY_DOWN, "scroll down / down arrow must return ECLOCK_KEY_DOWN");
    TEST_ASSERT(k2 != ECLOCK_KEY_ESC, "must not return ECLOCK_KEY_ESC");

    /* Test 3: SGR mouse scroll sequence \033[<64;30;10M */
    const char *s3 = "\033[<64;30;10M";
    ssize_t w3 = write(pfd[1], s3, strlen(s3));
    (void)w3;
    int k3 = terminal_poll_key(50);
    TEST_ASSERT(k3 == ECLOCK_KEY_IGNORE, "SGR mouse sequence must return ECLOCK_KEY_IGNORE");
    TEST_ASSERT(k3 != ECLOCK_KEY_ESC, "must not return ECLOCK_KEY_ESC");

    /* Test 4: Standalone ESC key \033 (no following bytes) */
    const char *s4 = "\033";
    ssize_t w4 = write(pfd[1], s4, strlen(s4));
    (void)w4;
    int k4 = terminal_poll_key(50);
    TEST_ASSERT(k4 == ECLOCK_KEY_ESC, "standalone ESC must return ECLOCK_KEY_ESC");

    /* Test 5: Normal key 'q' */
    const char *s5 = "q";
    ssize_t w5 = write(pfd[1], s5, strlen(s5));
    (void)w5;
    int k5 = terminal_poll_key(50);
    TEST_ASSERT(k5 == 'q', "normal key 'q' must return 'q'");

    close(pfd[1]);
    dup2(saved_stdin, STDIN_FILENO);
    close(saved_stdin);
}

void test_widget_runtime_free_fast_cleanup(void) {
    WidgetConfig wcfg;
    memset(&wcfg, 0, sizeof(wcfg));
    snprintf(wcfg.title, sizeof(wcfg.title), "test-long");
    wcfg.argc = 2;
    wcfg.argv[0] = "sleep";
    wcfg.argv[1] = "10";
    wcfg.refresh_secs = 60;
    wcfg.timeout_secs = 20;

    SecurityConfig sec;
    memset(&sec, 0, sizeof(sec));
    sec.allow_shell_command = true;

    WidgetRuntime wr;
    widget_runtime_init(&wr, &wcfg);
    widget_runtime_refresh(&wr, &sec);

    /* Allow the worker thread a moment to fork */
    usleep(50000); /* 50ms */
    TEST_ASSERT(wr.is_running, "widget worker thread must be running");

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    widget_runtime_free(&wr);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    long elapsed_ms = (t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000;
    TEST_ASSERT(!wr.is_running, "widget must no longer be running after free");
    TEST_ASSERT(elapsed_ms < 500, "widget_runtime_free must kill child and join immediately (< 500ms)");
}

void test_sky_city(void) {
    char path[] = "/tmp/elzo_test_sky_XXXXXX";
    int fd = mkstemp(path);
    TEST_ASSERT(fd >= 0, "temporary config");
    const char *text = "[sky]\ncity = \"São Paulo, SP, Brasil\"\nweather = false\nvisitors = false\n";
    TEST_ASSERT(write(fd, text, strlen(text)) == (ssize_t)strlen(text), "write config");
    close(fd);
    Config cfg;
    int loaded = config_load(&cfg, path);
    unlink(path);
    TEST_ASSERT_INT_EQ(loaded, 0, "load config");
    TEST_ASSERT_STR_EQ(cfg.sky.city, "São Paulo, SP, Brasil", "city");
    TEST_ASSERT(!cfg.sky.weather && cfg.sky.animations && !cfg.sky.visitors, "sky options");
    config_free(&cfg);
    config_default(&cfg);
    TEST_ASSERT_STR_EQ(cfg.sky.city, "", "no city, no lookup");
    TEST_ASSERT(cfg.sky.visitors, "visitors by default");
    config_free(&cfg);
}

void test_save_panels(void) {
    char path[] = "/tmp/elzo_test_panels_XXXXXX";
    int fd = mkstemp(path);
    TEST_ASSERT(fd >= 0, "temporary config");
    const char *before = "# meu\n[clock]\nsize = 3\n# panels = \"auto\"\n[sky]\ncity = \"Santos\"\n";
    TEST_ASSERT(write(fd, before, strlen(before)) == (ssize_t)strlen(before), "write config");
    close(fd);
    for (int mode = 2; mode >= 0; mode--) {
        TEST_ASSERT_INT_EQ(config_save_panels(path, (PanelMode)mode), 0, "save");
        Config cfg;
        TEST_ASSERT_INT_EQ(config_load(&cfg, path), 0, "load");
        TEST_ASSERT(cfg.clock.panels == (PanelMode)mode && cfg.clock.size == 3, "choice is back");
        TEST_ASSERT_STR_EQ(cfg.sky.city, "Santos", "other sections stay");
        config_free(&cfg);
    }
    char text[256] = {0};
    FILE *f = fopen(path, "r");
    TEST_ASSERT(f && fread(text, 1, sizeof(text) - 1, f) > 0, "read back");
    fclose(f);
    unlink(path);
    TEST_ASSERT_STR_EQ(text, "# meu\n[clock]\npanels = \"auto\"\nsize = 3\n# panels = \"auto\"\n[sky]\ncity = \"Santos\"\n",
                       "only one line changed");
    TEST_ASSERT(config_save_panels("/nonexistent/config.toml", PANELS_DARK) != 0, "nowhere to save");
}

void test_birthdays(void) {
    char path[] = "/tmp/elzo_test_cake_XXXXXX";
    int fd = mkstemp(path);
    TEST_ASSERT(fd >= 0, "temporary config");
    const char *text = "[sky]\nrest_after = 10\nbirthdays = [\"31/12 José\", \"1/2 Ana!\", \"3/4\", \"40/12 X\", \"bolo\", 7]\n";
    TEST_ASSERT(write(fd, text, strlen(text)) == (ssize_t)strlen(text), "write config");
    close(fd);
    Config cfg;
    int loaded = config_load(&cfg, path);
    unlink(path);
    TEST_ASSERT_INT_EQ(loaded, 0, "load config");
    TEST_ASSERT_INT_EQ(cfg.sky.rest_after, 10, "minutes to rest");
    TEST_ASSERT_INT_EQ(cfg.sky.birthday_count, 3, "only real dates");
    TEST_ASSERT_STR_EQ(cfg.sky.birthdays[0].name, "José", "name");
    TEST_ASSERT(cfg.sky.birthdays[0].day == 31 && cfg.sky.birthdays[0].month == 12, "date");
    TEST_ASSERT_STR_EQ(cfg.sky.birthdays[1].name, "Ana", "the mark is not part of the name");
    TEST_ASSERT(cfg.sky.birthdays[1].surprise && !cfg.sky.birthdays[0].surprise, "surprise party");
    TEST_ASSERT(!*cfg.sky.birthdays[2].name && cfg.sky.birthdays[2].month == 4, "name is optional");
    config_free(&cfg);
}
