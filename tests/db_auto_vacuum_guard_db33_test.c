/* db auto-vacuum guard module test (db-33):
   the database must keep SQLite's default
   auto_vacuum=NONE, which db.c never changes.
   The pragma guard reads only the four
   per-connection settings db.c applies, so
   PRAGMA auto_vacuum is the evidence only
   this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/auto_vacuum_guard_db33.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_mem(const char *schema) {
  sqlite3 *db = NULL;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err) != SQLITE_OK) {
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

int main(void) {
  tc_db_auto_vacuum_guard g;

  /* Argument guards. */
  CHECK(tc_db_auto_vacuum_guard_check(NULL, &g)
        == TC_DB_AUTO_VACUUM_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_auto_vacuum_guard_check(empty, NULL)
        == TC_DB_AUTO_VACUUM_GUARD_EINVAL);
  CHECK(tc_db_auto_vacuum_guard_problems(NULL) == -1);

  /* Default database: NONE, no problem, and a
     second audit agrees exactly (read-only);
     the pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_auto_vacuum_guard_check(empty, &g)
        == TC_DB_AUTO_VACUUM_GUARD_OK);
  CHECK(g.auto_vacuum == TC_DB_AUTO_VACUUM_NONE);
  CHECK(tc_db_auto_vacuum_guard_problems(&g) == 0);
  tc_db_auto_vacuum_guard g2;
  CHECK(tc_db_auto_vacuum_guard_check(empty, &g2)
        == TC_DB_AUTO_VACUUM_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Hand-converted databases: auto_vacuum set
     before the first table is the persistent
     header value a VACUUM conversion leaves.
     FULL and INCREMENTAL are both one problem. */
  sqlite3 *full = open_mem(
    "PRAGMA auto_vacuum=FULL;"
    "CREATE TABLE t(x);");
  CHECK(full != NULL);
  CHECK(tc_db_auto_vacuum_guard_check(full, &g)
        == TC_DB_AUTO_VACUUM_GUARD_OK);
  CHECK(g.auto_vacuum == TC_DB_AUTO_VACUUM_FULL);
  CHECK(tc_db_auto_vacuum_guard_problems(&g) == 1);
  sqlite3_close(full);

  sqlite3 *incr = open_mem(
    "PRAGMA auto_vacuum=INCREMENTAL;"
    "CREATE TABLE t(x);");
  CHECK(incr != NULL);
  CHECK(tc_db_auto_vacuum_guard_check(incr, &g)
        == TC_DB_AUTO_VACUUM_GUARD_OK);
  CHECK(g.auto_vacuum
        == TC_DB_AUTO_VACUUM_INCREMENTAL);
  CHECK(tc_db_auto_vacuum_guard_problems(&g) == 1);
  sqlite3_close(incr);

  if (fails) {
    printf("db-auto-vacuum-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-auto-vacuum-guard-ok\n");
  return 0;
}
