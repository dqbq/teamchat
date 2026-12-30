/* db application-id guard module test
   (db-35): the database must keep SQLite's
   default application_id 0, which db.c
   never changes. The pragma guard reads
   only the four per-connection settings
   db.c applies and user_version is the
   db-02 migration slot, so PRAGMA
   application_id is the evidence only
   this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/application_id_guard_db35.h"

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
  tc_db_application_id_guard g;

  /* Argument guards. */
  CHECK(tc_db_application_id_guard_check(NULL, &g)
        == TC_DB_APPLICATION_ID_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_application_id_guard_check(empty, NULL)
        == TC_DB_APPLICATION_ID_GUARD_EINVAL);
  CHECK(tc_db_application_id_guard_problems(NULL) == -1);

  /* Default database: application_id 0, no
     problem, and a second audit agrees
     exactly (read-only); the pre-filled
     struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_application_id_guard_check(empty, &g)
        == TC_DB_APPLICATION_ID_GUARD_OK);
  CHECK(g.application_id == 0);
  CHECK(tc_db_application_id_guard_problems(&g) == 0);
  tc_db_application_id_guard g2;
  CHECK(tc_db_application_id_guard_check(empty, &g2)
        == TC_DB_APPLICATION_ID_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign stamps: a positive id and a
     negative id are each one problem, and
     the raw value is reported as stamped. */
  sqlite3 *pos = open_mem(
    "PRAGMA application_id=12345;"
    "CREATE TABLE t(x);");
  CHECK(pos != NULL);
  CHECK(tc_db_application_id_guard_check(pos, &g)
        == TC_DB_APPLICATION_ID_GUARD_OK);
  CHECK(g.application_id == 12345);
  CHECK(tc_db_application_id_guard_problems(&g) == 1);
  sqlite3_close(pos);

  sqlite3 *neg = open_mem(
    "PRAGMA application_id=-7;"
    "CREATE TABLE t(x);");
  CHECK(neg != NULL);
  CHECK(tc_db_application_id_guard_check(neg, &g)
        == TC_DB_APPLICATION_ID_GUARD_OK);
  CHECK(g.application_id == -7);
  CHECK(tc_db_application_id_guard_problems(&g) == 1);
  sqlite3_close(neg);

  if (fails) {
    printf("db-application-id-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-application-id-guard-ok\n");
  return 0;
}
