#include "sanitize.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <regex.h>

char *sanitize_strip_control_chars(const char *input) {
    if (!input) return strdup("");
    size_t in_len = strlen(input);
    char *out = malloc(in_len + 1);
    if (!out) return strdup("");

    size_t o = 0;
    size_t i = 0;
    while (i < in_len) {
        char ch = input[i];
        if (ch == '\033') {
            i++;
            if (i < in_len && input[i] == '[') {
                i++;
                while (i < in_len && !isalpha((unsigned char)input[i])) {
                    i++;
                }
                if (i < in_len) i++;
            } else if (i < in_len && input[i] == ']') {
                i++;
                while (i < in_len) {
                    if (input[i] == '\007') {
                        i++;
                        break;
                    }
                    if (input[i] == '\033' && i + 1 < in_len && input[i + 1] == '\\') {
                        i += 2;
                        break;
                    }
                    i++;
                }
            }
            continue;
        }

        if (ch == '\n' || ch == '\t' || ch == '\r') {
            out[o++] = ch;
            i++;
            continue;
        }

        if ((unsigned char)ch < 32 || (unsigned char)ch == 127) {
            i++;
            continue;
        }

        out[o++] = ch;
        i++;
    }

    out[o] = '\0';
    return out;
}

static char *replace_regex(const char *src, const char *pattern, const char *replacement, int cflags) {
    regex_t reg;
    if (regcomp(&reg, pattern, cflags) != 0) {
        return strdup(src);
    }

    size_t cap = strlen(src) * 2 + 128;
    char *dest = malloc(cap);
    if (!dest) {
        regfree(&reg);
        return strdup(src);
    }
    dest[0] = '\0';

    const char *p = src;
    regmatch_t match;
    size_t d_len = 0;

    while (regexec(&reg, p, 1, &match, 0) == 0) {
        size_t prefix_len = (size_t)match.rm_so;
        size_t match_len = (size_t)(match.rm_eo - match.rm_so);
        (void)match_len;
        size_t repl_len = strlen(replacement);

        if (d_len + prefix_len + repl_len + 32 > cap) {
            cap = (cap * 2) + prefix_len + repl_len;
            char *new_dest = realloc(dest, cap);
            if (!new_dest) {
                free(dest);
                regfree(&reg);
                return strdup(src);
            }
            dest = new_dest;
        }

        memcpy(dest + d_len, p, prefix_len);
        d_len += prefix_len;
        memcpy(dest + d_len, replacement, repl_len);
        d_len += repl_len;
        dest[d_len] = '\0';

        p += match.rm_eo;
    }

    size_t rem = strlen(p);
    if (d_len + rem + 1 > cap) {
        char *new_dest = realloc(dest, d_len + rem + 1);
        if (new_dest) {
            dest = new_dest;
        }
    }
    memcpy(dest + d_len, p, rem);
    d_len += rem;
    dest[d_len] = '\0';

    regfree(&reg);
    return dest;
}

static char *redact_pem_blocks(const char *src) {
    if (!strstr(src, "PRIVATE KEY")) {
        return strdup(src);
    }
    size_t cap = strlen(src) + 64;
    char *dest = malloc(cap);
    if (!dest) return strdup(src);
    dest[0] = '\0';

    char *copy = strdup(src);
    if (!copy) {
        free(dest);
        return strdup(src);
    }

    char *line = strtok(copy, "\n");
    bool in_pem = false;
    size_t d_len = 0;

    while (line) {
        if (strstr(line, "BEGIN") && strstr(line, "PRIVATE KEY")) {
            in_pem = true;
            const char *redacted = "[REDACTED_PRIVATE_KEY]\n";
            size_t rlen = strlen(redacted);
            memcpy(dest + d_len, redacted, rlen);
            d_len += rlen;
            dest[d_len] = '\0';
            line = strtok(NULL, "\n");
            continue;
        }
        if (in_pem) {
            if (strstr(line, "END") && strstr(line, "PRIVATE KEY")) {
                in_pem = false;
            }
            line = strtok(NULL, "\n");
            continue;
        }
        size_t llen = strlen(line);
        if (d_len + llen + 2 > cap) {
            cap = (cap * 2) + llen + 2;
            char *new_dest = realloc(dest, cap);
            if (new_dest) dest = new_dest;
        }
        memcpy(dest + d_len, line, llen);
        d_len += llen;
        dest[d_len++] = '\n';
        dest[d_len] = '\0';
        line = strtok(NULL, "\n");
    }

    free(copy);
    return dest;
}

char *sanitize_redact_secrets(const char *input) {
    if (!input) return strdup("");

    char *cur = strdup(input);
    char *next;

    /* Google OAuth token */
    next = replace_regex(cur, "ya29\\.[A-Za-z0-9_\\-]+", "[REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    /* GitHub PATs */
    next = replace_regex(cur, "ghp_[A-Za-z0-9]{20,}", "[REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    next = replace_regex(cur, "github_pat_[A-Za-z0-9_]{20,}", "[REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    /* Google API key */
    next = replace_regex(cur, "AIza[0-9A-Za-z_\\-]{20,}", "[REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    /* OpenAI-like */
    next = replace_regex(cur, "sk-[A-Za-z0-9]{20,}", "[REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    /* Bearer token */
    next = replace_regex(cur, "(bearer|Bearer)[ \t]+[A-Za-z0-9_\\.\\-~/+=]+", "Bearer [REDACTED]", REG_EXTENDED);
    free(cur); cur = next;

    /* JWT */
    next = replace_regex(cur, "eyJ[A-Za-z0-9_\\-]{10,}\\.[A-Za-z0-9_\\-]{10,}\\.[A-Za-z0-9_\\-]+", "[REDACTED_JWT]", REG_EXTENDED);
    free(cur); cur = next;

    /* Passwords and client secrets */
    next = replace_regex(cur, "(password|client_secret|api_key|secret)[ \t]*[:=][ \t]*[^ \t\r\n]+", "$1=[REDACTED]", REG_EXTENDED | REG_ICASE);
    free(cur); cur = next;

    /* PEM blocks */
    next = redact_pem_blocks(cur);
    free(cur); cur = next;

    return cur;
}

static bool looks_like_date(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    const char *days[] = {
        "mon", "tue", "wed", "thu", "fri", "sat", "sun",
        "seg", "ter", "qua", "qui", "sex", "sáb", "sab", "dom",
        NULL
    };
    for (int i = 0; days[i]; i++) {
        size_t dlen = strlen(days[i]);
        if (strncasecmp(s, days[i], dlen) == 0) return true;
    }
    if (strncasecmp(s, "all-day", 7) == 0 || strncasecmp(s, "all day", 7) == 0) return true;
    if (isdigit((unsigned char)s[0]) && isdigit((unsigned char)s[1]) &&
        isdigit((unsigned char)s[2]) && isdigit((unsigned char)s[3]) && s[4] == '-') {
        return true;
    }
    return false;
}

char *sanitize_mask_agenda_line(const char *line) {
    if (!line) return strdup("");
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\0') return strdup(line);

    if (strncasecmp(p, "all-day", 7) == 0 || strncasecmp(p, "all day", 7) == 0) {
        return strdup("all-day •••");
    }

    if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) && p[2] == ':' &&
        isdigit((unsigned char)p[3]) && isdigit((unsigned char)p[4])) {
        char time_buf[6];
        memcpy(time_buf, p, 5);
        time_buf[5] = '\0';
        char res[64];
        snprintf(res, sizeof(res), "%s •••", time_buf);
        return strdup(res);
    }

    if (looks_like_date(p) && !strchr(p, ':')) {
        return strdup(line);
    }

    return strdup("•••");
}
