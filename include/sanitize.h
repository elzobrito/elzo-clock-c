#ifndef ECLOCK_SANITIZE_H
#define ECLOCK_SANITIZE_H

#include <stdbool.h>

char *sanitize_strip_control_chars(const char *input);
char *sanitize_redact_secrets(const char *input);
char *sanitize_mask_agenda_line(const char *line);

#endif /* ECLOCK_SANITIZE_H */
