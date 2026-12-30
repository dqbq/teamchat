/* api module: HTTP status reason phrase, single truth (api-08).
   The server entry point spelled the same phrases at every
   send_resp_status call site ("Bad Request" alone at a dozen
   sites) and re-derived them with a ternary chain for the POST
   handler, so a status and its phrase could drift apart -- a
   403 carrying "Bad Request" would still compile and ship.
   One pure mapping owns the pairing now; the entry point owns
   transport and passes only the numeric status.
   Pure: no socket, no SQL, no env, no allocation; the returned
   string is a string literal the caller must not free. */
#ifndef TEAMCHAT_API_STATUS_REASON_H
#define TEAMCHAT_API_STATUS_REASON_H

/* Reason phrase for a status this server emits: 200, 400, 403,
   404, 405, 413 and 500 map to their standard phrases, exactly
   as the call sites spelled them before extraction. Any other
   status returns "Unknown" -- never a guessed phrase for a
   code the server does not send, so a future status added at a
   call site without extending this table is visible in the
   response line instead of silently mislabelled. */
const char *tc_api_status_reason(int status);

#endif
