/* api module: application/x-www-form-urlencoded decoding and
   raw query-value extraction (arch-08). Pure string work: no
   socket, no SQL, no server wiring. teamserver owns transport;
   this module owns how a form body / query string is read, so
   the rules live in one tested place instead of statics inside
   the server translation unit.

   Decoding rules: '+' is a space; %XX with two hex digits is
   that byte, except %00 which stays literal "%00" (an embedded
   NUL would silently truncate every later C-string read of the
   value). A '%' not followed by two hex digits stays literal,
   so "%zz" can never forge a NUL either. */
#ifndef TEAMCHAT_API_FORM_H
#define TEAMCHAT_API_FORM_H
#include <stddef.h>

/* Decode in place; the result is never longer than the input.
   NULL is a no-op. */
void tc_api_urldecode(char *s);

/* Form field lookup in a urlencoded body ("k=v&k2=v2"): 1 when
   key is present at a field boundary (start or after '&'),
   value copied to out (truncated to n-1) and url-decoded;
   0 when absent. NULL body/key/out or n==0 returns 0. */
int tc_api_form_field(const char *body, const char *key,
                      char *out, size_t n);

/* Raw (still encoded) query value for key in a request buffer:
   1 present (value copied, may be ""), 0 absent, -1 present
   but too long for out — caller must treat -1 as invalid,
   never parse a truncated prefix. Key must follow '?' or '&'
   so e.g. xsince= does not masquerade as since=. */
int tc_api_query_value(const char *buf, const char *key,
                       char *out, size_t n);

#endif
