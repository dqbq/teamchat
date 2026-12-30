/* db encoding guard module test (db-34):
   the database must keep SQLite's default
   UTF-8 text encoding, which db.c never
   changes. The pragma guard reads only the
   four per-connection settings db.c applies,
   so PRAGMA encoding is the evidence only
   this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/encoding_guard_db34.h"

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
  tc_db_encoding_guard g;

  /* Argument guards. */
  CHECK(tc_db_encoding_guard_check(NULL, &g)
        == TC_DB_ENCODING_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_encoding_guard_check(empty, NULL)
        == TC_DB_ENCODING_GUARD_EINVAL);
  CHECK(tc_db_encoding_guard_problems(NULL) == -1);

  /* Default database: UTF-8, no problem, and a
     second audit agrees exactly (read-only);
     the pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_encoding_guard_check(empty, &g)
        == TC_DB_ENCODING_GUARD_OK);
  CHECK(strcmp(g.encoding, "UTF-8") == 0);
  CHECK(tc_db_encoding_guard_problems(&g) == 0);
  tc_db_encoding_guard g2;
  CHECK(tc_db_encoding_guard_check(empty, &g2)
        == TC_DB_ENCODING_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Hand-created UTF-16 databases: the encoding
     is set before the first table exists, which
     is the only point SQLite lets it be chosen.
     Both byte orders are one problem each. */
  sqlite3 *le = open_mem(
    "PRAGMA encoding='UTF-16le';"
    "CREATE TABLE t(x);");
  CHECK(le != NULL);
  CHECK(tc_db_encoding_guard_check(le, &g)
        == TC_DB_ENCODING_GUARD_OK);
  CHECK(strcmp(g.encoding, "UTF-16le") == 0);
  CHECK(tc_db_encoding_guard_problems(&g) == 1);
  sqlite3_close(le);

  sqlite3 *be = open_mem(
    "PRAGMA encoding='UTF-16be';"
    "CREATE TABLE t(x);");
  CHECK(be != NULL);
  CHECK(tc_db_encoding_guard_check(be, &g)
        == TC_DB_ENCODING_GUARD_OK);
  CHECK(strcmp(g.encoding, "UTF-16be") == 0);
  CHECK(tc_db_encoding_guard_problems(&g) == 1);
  sqlite3_close(be);

  if (fails) {
    printf("db-encoding-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-encoding-guard-ok\n");
  return 0;
}
