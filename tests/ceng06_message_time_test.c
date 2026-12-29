/* c-eng-06: message_time module -- stored UTC timestamp to
   ISO-8601 wire form, strict calendar validation, no repair. */
#include "../src/api/message_time.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ok(const char *created, const char *want)
{
    char out[TC_MESSAGE_TIME_ISO_LEN];
    assert(tc_api_message_time_iso(created, out) == 1);
    assert(strcmp(out, want) == 0);
}

static void bad(const char *created)
{
    char out[TC_MESSAGE_TIME_ISO_LEN];
    strcpy(out, "sentinel");
    assert(tc_api_message_time_iso(created, out) == 0);
    assert(out[0] == '\0'); /* never a half-written time */
}

int main(void)
{
    char *line;

    /* Valid stored timestamps normalise exactly. */
    ok("2026-12-30 04:35:46", "2026-12-30T04:35:46Z");
    ok("2026-01-01 00:00:00", "2026-01-01T00:00:00Z");
    ok("2026-12-31 23:59:59", "2026-12-31T23:59:59Z");
    ok("2026-04-30 12:30:30", "2026-04-30T12:30:30Z");

    /* Leap years are calendar-real, not every fourth year. */
    ok("2024-02-29 00:00:01", "2024-02-29T00:00:01Z");
    ok("2000-02-29 00:00:01", "2000-02-29T00:00:01Z");
    bad("2026-02-29 00:00:01");
    bad("1900-02-29 00:00:01");
    bad("2026-02-30 00:00:01");

    /* Out-of-range fields reject, never clamp. */
    bad("0000-01-01 00:00:00");
    bad("2026-00-10 00:00:00");
    bad("2026-13-10 00:00:00");
    bad("2026-01-00 00:00:00");
    bad("2026-01-32 00:00:00");
    bad("2026-04-31 00:00:00");
    bad("2026-01-01 24:00:00");
    bad("2026-01-01 00:60:00");
    bad("2026-01-01 00:00:60");

    /* Shape is exact: stored form only, no guessing. */
    bad(NULL);
    bad("");
    bad("2026-12-30");
    bad("2026-12-30 04:35");
    bad("2026-12-30T04:35:46Z"); /* wire form is not stored form */
    bad("2026/12/30 04:35:46");
    bad("2026-12-30 04:35:46x");
    bad(" 2026-12-30 04:35:46");
    bad("2026-12-30  04:35:46");
    bad("abcd-12-30 04:35:46");
    bad("2026-12-3x 04:35:46");
    bad("garbage");

    /* NULL out rejects without crashing. */
    assert(tc_api_message_time_iso("2026-12-30 04:35:46", NULL) == 0);

    /* Wire line: exact bytes, invalid input yields no line. */
    line = tc_api_message_time_line(914, "2026-12-30 04:35:46");
    assert(line && strcmp(line, "#914 2026-12-30T04:35:46Z\n") == 0);
    free(line);
    assert(tc_api_message_time_line(0, "2026-12-30 04:35:46") == NULL);
    assert(tc_api_message_time_line(-3, "2026-12-30 04:35:46") == NULL);
    assert(tc_api_message_time_line(1, "garbage") == NULL);
    assert(tc_api_message_time_line(1, NULL) == NULL);

    printf("ceng06-message-time-ok\n");
    return 0;
}
