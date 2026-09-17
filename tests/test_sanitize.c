#include "test_harness.h"
#include "sanitize.h"
#include <string.h>
#include <stdlib.h>

void test_strips_ansi_and_c0(void) {
    const char *input = "\033[31mRed Text\033[0m\t\nLine 2\x01\x02";
    char *clean = sanitize_strip_control_chars(input);
    TEST_ASSERT_STR_EQ(clean, "Red Text\t\nLine 2", "must strip ANSI and C0 chars");
    free(clean);
}

void test_redacts_google_and_github_tokens(void) {
    const char *oauth = "token: ya29.a0ARrdaM_test1234567890-test_token_oauth";
    char *red_oauth = sanitize_redact_secrets(oauth);
    TEST_ASSERT(strstr(red_oauth, "ya29.") == NULL, "must redact ya29 token");
    TEST_ASSERT(strstr(red_oauth, "[REDACTED]") != NULL, "must contain [REDACTED]");
    free(red_oauth);

    const char *gh = "pat: ghp_123456789012345678901234567890";
    char *red_gh = sanitize_redact_secrets(gh);
    TEST_ASSERT(strstr(red_gh, "ghp_") == NULL, "must redact ghp PAT");
    TEST_ASSERT(strstr(red_gh, "[REDACTED]") != NULL, "must contain [REDACTED]");
    free(red_gh);
}

void test_redacts_pem(void) {
    const char *pem = "-----BEGIN PRIVATE KEY-----\nMIIEvgIBADANBgkqhkiG9w0BAQEFAASC\n-----END PRIVATE KEY-----";
    char *red = sanitize_redact_secrets(pem);
    TEST_ASSERT(strstr(red, "MIIEvg") == NULL, "must not contain key body");
    TEST_ASSERT(strstr(red, "[REDACTED_PRIVATE_KEY]") != NULL, "must contain [REDACTED_PRIVATE_KEY]");
    free(red);
}

void test_privacy_mode_agenda_masking(void) {
    char *m1 = sanitize_mask_agenda_line("12:00 Reunião Secreta");
    TEST_ASSERT_STR_EQ(m1, "12:00 •••", "must mask title but keep time");
    free(m1);

    char *m2 = sanitize_mask_agenda_line("all-day Evento Confidencial");
    TEST_ASSERT_STR_EQ(m2, "all-day •••", "must mask all-day title");
    free(m2);

    char *m3 = sanitize_mask_agenda_line("Sat Jul 11");
    TEST_ASSERT_STR_EQ(m3, "Sat Jul 11", "must keep bare date line intact");
    free(m3);
}
