/* security/reply_integrity implementation: see the header. */
#include "reply_integrity.h"
#include <limits.h>
#include <stddef.h>

int tc_security_reply_valid(sqlite3 *db, long room_id, long reply_to) {
  sqlite3_stmt *st;
  int found = 0;
  if (reply_to == 0) return 1; /* not a reply: nothing to check */
  if (!db || room_id <= 0 || reply_to < 0) return 0;
  if (sqlite3_prepare_v2(db,
          "SELECT 1 FROM messages WHERE id=? AND room_id=?",
          -1, &st, NULL) != SQLITE_OK)
    return 0; /* cannot prove same-room: fail closed */
  sqlite3_bind_int64(st, 1, reply_to);
  sqlite3_bind_int64(st, 2, room_id);
  if (sqlite3_step(st) == SQLITE_ROW) found = 1;
  sqlite3_finalize(st);
  return found;
}

long tc_security_reply_sanitise(sqlite3 *db, long room_id, long reply_to) {
  return tc_security_reply_valid(db, room_id, reply_to) ? reply_to : 0;
}

int tc_security_reply_parse(const char *s, long *out) {
  long v = 0;
  if (!out) return 0;
  *out = 0;
  if (!s) return 0;
  if (!*s) return 1; /* absent/empty field: not a reply */
  for (const char *p = s; *p; p++) {
    if (*p < '0' || *p > '9') return 0;
    int digit = *p - '0';
    if (v > (LONG_MAX - digit) / 10) return 0; /* would overflow */
    v = v * 10 + digit;
  }
  *out = v;
  return 1;
}
