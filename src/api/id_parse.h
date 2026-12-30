/* api module: strict positive-id parsing (api-05).
   The CLI's id-taking commands (task-status, replies, message,
   task) each copy-pasted the same strtol shape: a leading digit
   and nothing after the number, so "12junk" and "-3" are refused,
   never silently read as 12. None of the four copies checked
   errno, so an id past LONG_MAX saturated to LONG_MAX and was
   reported as "no message #9223372036854775807" -- a not-found
   verdict for input that was never a valid id. One module owns
   the shape now: digits only, value >= 1, fits in long.
   Pure: no SQL, no socket, no env; the caller owns the error
   wording ("invalid message id" vs "invalid task id"). */
#ifndef TEAMCHAT_API_ID_PARSE_H
#define TEAMCHAT_API_ID_PARSE_H

/* Parse a positive row id. Returns 1 and sets *out (>= 1) on
   success; returns 0 and leaves *out untouched for NULL, empty,
   signed, spaced, junk-suffixed, zero, or overflowing input.
   Leading zeros are accepted ("007" is id 7), matching the
   strtol behaviour the four CLI sites had before extraction. */
int tc_api_parse_id(const char *value, long *out);

#endif
