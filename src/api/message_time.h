/* api module: message timestamp normalisation (c-eng-06).
   Pure: no socket, no storage, no environment. The messages
   table stores `created` as SQLite CURRENT_TIMESTAMP text,
   "YYYY-MM-DD HH:MM:SS" in UTC, but /api/messages carries no
   date, so the staged day-divider (design-04/design-09,
   upgrade-lab #899) cannot group messages by day without
   faking one. This module is the single truth that turns a
   stored timestamp into the wire form clients can parse:
   ISO-8601 UTC, "YYYY-MM-DDTHH:MM:SSZ".

   UTC on the wire, deliberately: the local calendar day a
   divider should show depends on the reader's timezone, so
   grouping is the client's job. Emitting a UTC date label
   here would mis-group messages near local midnight.

   Validation is strict and calendar-real: exact shape, real
   month lengths, leap years honoured (2000-02-29 valid,
   1900-02-29 and 2026-02-29 not), hour 0-23, minute and
   second 0-59. Anything else -- NULL, empty, truncated,
   trailing junk, a 'T' separator in stored text -- is
   rejected, never repaired or guessed. Callers omit a
   rejected row rather than invent a time for it. */
#ifndef TEAMCHAT_API_MESSAGE_TIME_H
#define TEAMCHAT_API_MESSAGE_TIME_H

/* "YYYY-MM-DDTHH:MM:SSZ" plus the terminating NUL. */
#define TC_MESSAGE_TIME_ISO_LEN 21

/* Normalise a stored "YYYY-MM-DD HH:MM:SS" UTC timestamp to
   ISO-8601 UTC in out (TC_MESSAGE_TIME_ISO_LEN bytes).
   Returns 1 on success. On rejection returns 0 and, when out
   is non-NULL, sets out to "" so a caller cannot read a
   half-written time. */
int tc_api_message_time_iso(const char *created,
                            char out[TC_MESSAGE_TIME_ISO_LEN]);

/* One /api/message-times wire line: "#<id> <iso-time>\n".
   Malloc'd, caller frees. NULL when id <= 0 or the stored
   timestamp is rejected: no line is better than a fake one. */
char *tc_api_message_time_line(long long id, const char *created);

#endif
