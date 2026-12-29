/* message_time implementation: see message_time.h.
   Fail closed on every malformed input; never repair. */
#include "message_time.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int digit_at(const char *s, size_t i)
{
    return s[i] >= '0' && s[i] <= '9';
}

static int field2(const char *s, size_t i)
{
    return (s[i] - '0') * 10 + (s[i + 1] - '0');
}

static int is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int tc_api_message_time_iso(const char *created,
                            char out[TC_MESSAGE_TIME_ISO_LEN])
{
    static const int month_days[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int year, month, day, hour, minute, second, max_day;
    size_t i;

    if (out)
        out[0] = '\0';
    if (!created || !out)
        return 0;
    /* Exact stored shape only: "YYYY-MM-DD HH:MM:SS". */
    if (strlen(created) != 19)
        return 0;
    if (created[4] != '-' || created[7] != '-' || created[10] != ' '
        || created[13] != ':' || created[16] != ':')
        return 0;
    for (i = 0; i < 19; i++) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16)
            continue;
        if (!digit_at(created, i))
            return 0;
    }
    year = field2(created, 0) * 100 + field2(created, 2);
    month = field2(created, 5);
    day = field2(created, 8);
    hour = field2(created, 11);
    minute = field2(created, 14);
    second = field2(created, 17);
    if (year < 1 || month < 1 || month > 12)
        return 0;
    max_day = month_days[month - 1];
    if (month == 2 && is_leap(year))
        max_day = 29;
    if (day < 1 || day > max_day)
        return 0;
    if (hour > 23 || minute > 59 || second > 59)
        return 0;
    /* Shape and ranges proven above, so copying the fields and
       swapping the separator for 'T' plus a 'Z' suffix is exact. */
    memcpy(out, created, 10);
    out[10] = 'T';
    memcpy(out + 11, created + 11, 8);
    out[19] = 'Z';
    out[20] = '\0';
    return 1;
}

char *tc_api_message_time_line(long long id, const char *created)
{
    char iso[TC_MESSAGE_TIME_ISO_LEN];
    char *line;
    int need;

    if (id <= 0)
        return NULL;
    if (!tc_api_message_time_iso(created, iso))
        return NULL;
    need = snprintf(NULL, 0, "#%lld %s\n", id, iso);
    if (need < 0)
        return NULL;
    line = malloc((size_t)need + 1);
    if (!line)
        return NULL;
    snprintf(line, (size_t)need + 1, "#%lld %s\n", id, iso);
    return line;
}
