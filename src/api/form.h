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
   key is present at a field boundary (start or after '&') and
   its url-decoded value fits out, copied decoded; 0 when
   absent; -1 when present but the decoded value does not fit
   (api-07) -- caller must treat -1 as invalid, never use a
   truncated prefix: a 128-byte agent= used to land under its
   127-byte prefix, an identity the poster never named, the
   same shape tc_api_query_value already refuses for query
   params. Decoded length decides, so %61 repeated 127 times
   fits a 128-byte out and lands whole. On 0 and -1 out is
   left untouched, so a caller default ("" owner token, "0"
   reply_to) survives an over-long field. NULL body/key/out
   or n==0 returns 0. */
int tc_api_form_field(const char *body, const char *key,
                      char *out, size_t n);

/* Raw (still encoded) query value for key in a request target
   ("/api/messages?room=lab&since=3"): 1 present (value copied,
   may be ""), 0 absent, -1 present but too long for out —
   caller must treat -1 as invalid, never parse a truncated
   prefix. Only the target's query string is read, at parameter
   boundaries (first '?' opens it, '&' separates), so xsince=
   does not masquerade as since=, a '?' inside a value starts
   no new parameter, and headers/body can never supply a
   since=/limit=/timeout= the query did not — the same
   target-only rule room= already follows (room_param.h).
   First occurrence wins. */
int tc_api_query_value(const char *target, const char *key,
                       char *out, size_t n);

#endif
