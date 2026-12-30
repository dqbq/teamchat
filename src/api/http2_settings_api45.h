/* api module: judge the declared
   HTTP2-Settings request field
   (api-45), after api-44
   Want-Repr-Digest. Upgrade
   (api-32) refuses "Upgrade: h2c",
   but the companion field of the
   h2c upgrade (RFC 9113 3.2) was
   left inert: a client sending
   "HTTP2-Settings: AAMAAABk" hands
   this origin its HTTP/2 SETTINGS
   for a protocol switch, yet this
   origin speaks HTTP/1.x only, has
   no h2c handler and never applies
   those settings. Silently serving
   it gave false assurance that the
   settings took effect. The
   truthful answer is 400 before
   the handler; resend without the
   field over plain HTTP. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one valid settings
   payload -- garbage, inner space,
   quoted, padded ("=" padding is
   not the RFC 9113 shape), a
   length no base64url value has,
   or a payload that is not a
   whole number of 6-byte SETTINGS
   entries -- no readable settings,
   inert rather than refused on a
   guess, mirroring api-44.
   One valid payload (unpadded
   base64url decoding to at least
   one 6-byte entry: 16-bit
   identifier + 32-bit value) in
   any HTTP2-Settings field is
   refused on any method;
   duplicates combine (RFC 9110
   5.3), so a valid payload in any
   of them declares the settings.
   Exact case-insensitive name
   match, so lookalikes
   (HTTP2-Settings2,
   X-HTTP2-Settings, Upgrade,
   Connection) and body lines are
   inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_HTTP2_SETTINGS_API45_H
#define TEAMCHAT_API_HTTP2_SETTINGS_API45_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   HTTP2-Settings payload this
   origin cannot honour (400).
   Absent, empty or invalid-payload
   is 0. Header block end by byte
   scan (CRLFCRLF or LFLF). NULL
   with len>0 is bad; NULL or
   empty buf is 0. */
int tc_api_http2_settings_bad_api45(
    const char *buf, size_t len);
#endif
