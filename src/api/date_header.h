/* api module: Date header line for a response (api-10).
   RFC 9110 6.6.1: an origin server MUST send a Date header
   field in all responses, except a small set of status codes
   this server never emits (1xx, 5xx-without-clock). This
   server sent none on any response -- 200, 404 and 405 alike
   -- so a client or cache had no origin timestamp to age or
   log against. This module owns only the IMF-fixdate line
   bytes (RFC 9110 5.6.7) for a caller-supplied epoch second;
   the entry point owns the clock. Pure: no socket, no SQL,
   no env, no allocation, no libc time conversion, so the
   calendar maths is unit-testable at fixed epochs. */
#ifndef TEAMCHAT_API_DATE_HEADER_H
#define TEAMCHAT_API_DATE_HEADER_H
#include <stddef.h>

/* Write "Date: <Day>, DD Mon YYYY HH:MM:SS GMT\r\n"
   (NUL-terminated) into out and return 1. Fail closed with
   an empty string and return 0 when epoch_seconds is before
   1970 or past 9999-12-31 23:59:59 UTC (the IMF-fixdate
   year is exactly four digits), or when out is NULL or too
   small for the whole line: a truncated or guessed Date is
   never emitted, and the caller can pass the buffer on
   unconditionally. */
int tc_api_date_header(long long epoch_seconds, char *out,
                       size_t cap);

#endif
