/* db schema-format guard module test
   (db-38): the database must keep the
   header schema format at 4, which db.c
   never changes. The pragma guard reads
   only the four per-connection settings
   db.c applies and the auto-vacuum,
   encoding, application-id, page-size
   and default-cache-size guards read
   only their own header fields, so the
   schema format at offset 44 is the
   evidence only this guard reads. File
   databases, because the format is a
   persistent header field; the legacy
   database is created with
   SQLITE_DBCONFIG_LEGACY_FILE_FORMAT
   before its first table (the old
   PRAGMA legacy_file_format is a no-op
   in current SQLite), the only way a
   format-1 file comes to exist. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/schema_format_guard_db38.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_file(const char *path,
                          const char *schema) {
  unlink(path);
  sqlite3 *db = NULL;
  if (sqlite3_open(path, &db) != SQLITE_OK) return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err) != SQLITE_OK) {
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

int main(void) {
  tc_db_schema_format_guard g;

  /* Argument guards. */
  CHECK(tc_db_schema_format_guard_check(NULL, &g)
        == TC_DB_SCHEMA_FORMAT_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db38-schema-format-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_schema_format_guard_check(empty, NULL)
        == TC_DB_SCHEMA_FORMAT_GUARD_EINVAL);
  CHECK(tc_db_schema_format_guard_problems(NULL) == -1);

  /* Default database: format 4, no
     problem, and a second audit agrees
     exactly (read-only); the pre-filled
     struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_schema_format_guard_check(empty, &g)
        == TC_DB_SCHEMA_FORMAT_GUARD_OK);
  CHECK(g.schema_format == 4);
  CHECK(tc_db_schema_format_guard_problems(&g) == 0);
  tc_db_schema_format_guard g2;
  CHECK(tc_db_schema_format_guard_check(empty, &g2)
        == TC_DB_SCHEMA_FORMAT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Legacy database: one problem, the raw
     format reported as stored, and the
     format survives close/reopen -- it
     lives in the file header, not the
     connection. */
  unlink("/tmp/db38-schema-format-legacy.db");
  sqlite3 *legacy = NULL;
  CHECK(sqlite3_open(
    "/tmp/db38-schema-format-legacy.db",
    &legacy) == SQLITE_OK);
  CHECK(sqlite3_db_config(legacy,
    SQLITE_DBCONFIG_LEGACY_FILE_FORMAT, 1, NULL)
    == SQLITE_OK);
  CHECK(sqlite3_exec(legacy, "CREATE TABLE t(x);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(legacy != NULL);
  CHECK(tc_db_schema_format_guard_check(legacy, &g)
        == TC_DB_SCHEMA_FORMAT_GUARD_OK);
  CHECK(g.schema_format == 1);
  CHECK(tc_db_schema_format_guard_problems(&g) == 1);
  sqlite3_close(legacy);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db38-schema-format-legacy.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_schema_format_guard_check(again, &g)
        == TC_DB_SCHEMA_FORMAT_GUARD_OK);
  CHECK(g.schema_format == 1);
  CHECK(tc_db_schema_format_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct names one problem. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_schema_format_guard_check(mem, &g)
        == TC_DB_SCHEMA_FORMAT_GUARD_ESQLITE);
  CHECK(g.schema_format == 0);
  CHECK(tc_db_schema_format_guard_problems(&g) == 1);
  sqlite3_close(mem);

  if (fails) {
    printf("db-schema-format-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-schema-format-guard-ok\n");
  return 0;
}
