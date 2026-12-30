/* db default-cache-size guard module test
   (db-37): the database must keep the
   header default_cache_size at SQLite's
   default (-2000), which db.c never
   changes. The pragma
   guard reads only the four per-connection
   settings db.c applies and the auto-vacuum,
   encoding, application-id and page-size
   guards read only their own header fields,
   so PRAGMA default_cache_size is the
   evidence only this guard reads. File
   databases, because the stamp is a
   persistent header field. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/default_cache_size_guard_db37.h"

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
  tc_db_default_cache_size_guard g;

  /* Argument guards. */
  CHECK(tc_db_default_cache_size_guard_check(NULL, &g)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db37-default-cache-size-unset.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_default_cache_size_guard_check(empty, NULL)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_EINVAL);
  CHECK(tc_db_default_cache_size_guard_problems(NULL) == -1);

  /* Default database: stamp -2000, no
     problem,
     and a second audit agrees exactly
     (read-only); the pre-filled struct
     carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_default_cache_size_guard_check(empty, &g)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK);
  CHECK(g.default_cache_size == -2000);
  CHECK(tc_db_default_cache_size_guard_problems(&g) == 0);
  tc_db_default_cache_size_guard g2;
  CHECK(tc_db_default_cache_size_guard_check(empty, &g2)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign stamp: one problem, the raw
     value reported as stored, and the stamp
     survives close/reopen -- it lives in
     the file header, not the connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db37-default-cache-size-stamped.db",
    "CREATE TABLE t(x);"
    "PRAGMA default_cache_size=777;");
  CHECK(stamped != NULL);
  CHECK(tc_db_default_cache_size_guard_check(stamped, &g)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK);
  CHECK(g.default_cache_size == 777);
  CHECK(tc_db_default_cache_size_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db37-default-cache-size-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_default_cache_size_guard_check(again, &g)
        == TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK);
  CHECK(g.default_cache_size == 777);
  CHECK(tc_db_default_cache_size_guard_problems(&g) == 1);
  sqlite3_close(again);

  if (fails) {
    printf("db-default-cache-size-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-default-cache-size-guard-ok\n");
  return 0;
}
