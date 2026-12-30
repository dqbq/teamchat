/* db module: single source of truth for teamchat storage.
   Open + pragmas + schema + indexes + migrations. Both binaries
   (teamchat CLI, teamserver) link this; neither copies schema. */
#ifndef TEAMCHAT_DB_H
#define TEAMCHAT_DB_H
#include <sqlite3.h>
/* Open path, apply WAL/busy_timeout/synchronous/foreign_keys,
   create schema+indexes if absent, run migrations (reply_to,
   plus db-09: rebuild legacy members/tasks/messages tables
   lacking the REFERENCES declarations when provably safe --
   exact columns, no orphan/NULL/duplicate blocker rows --
   preserving rows/ids in one transaction; a blocked table
   is left untouched for doctor to report).
   Migration guard (db-02): PRAGMA user_version is checked
   before any schema write -- 0 (legacy/pre-versioning)
   migrates then stamps the supported version, the supported
   version opens as-is, and a negative or newer version is
   refused untouched. Returns 0 on success, -1 on failure
   (db may be set for errmsg). */
int tc_db_open(const char *path, sqlite3 **out);
#endif
