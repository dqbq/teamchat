/* db module: single source of truth for teamchat storage.
   Open + pragmas + schema + indexes + migrations. Both binaries
   (teamchat CLI, teamserver) link this; neither copies schema. */
#ifndef TEAMCHAT_DB_H
#define TEAMCHAT_DB_H
#include <sqlite3.h>
/* Open path, apply WAL/busy_timeout/synchronous/foreign_keys,
   create schema+indexes if absent, run migrations (reply_to).
   Returns 0 on success, -1 on failure (db may be set for errmsg). */
int tc_db_open(const char *path, sqlite3 **out);
#endif
