/* db stat-table guard module test
   (db-42): db.c never runs ANALYZE,
   so no sqlite_stat1 / sqlite_stat4
   table belongs in a teamchat
   database. The extra-table guard
   excludes every sqlite_* table and
   the autoincrement guard owns
   sqlite_sequence only, so these
   tables are the evidence only this
   guard reads. File databases,
   because the tables are persistent
   schema objects; the foreign claim
   is a real ANALYZE, the only way
   the tables come to exist (the
   sqlite_ name prefix is reserved,
   so they cannot be hand-created). */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/stat_table_guard_db42.h"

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
  tc_db_stat_table_guard g;

  /* Argument guards. */
  CHECK(tc_db_stat_table_guard_check(NULL, &g)
        == TC_DB_STAT_TABLE_GUARD_EINVAL);
  sqlite3 *plain = open_file(
    "/tmp/db42-stat-table-plain.db",
    "CREATE TABLE t(x);"
    "CREATE INDEX t_x ON t(x);"
    "INSERT INTO t VALUES (1),(2),(3);");
  CHECK(plain != NULL);
  CHECK(tc_db_stat_table_guard_check(plain, NULL)
        == TC_DB_STAT_TABLE_GUARD_EINVAL);
  CHECK(tc_db_stat_table_guard_problems(NULL) == -1);

  /* No ANALYZE ever ran: zero tables,
     no problem, and a second audit
     agrees exactly (read-only); the
     pre-filled struct carries no
     stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_stat_table_guard_check(plain, &g)
        == TC_DB_STAT_TABLE_GUARD_OK);
  CHECK(g.stat_tables == 0);
  CHECK(tc_db_stat_table_guard_problems(&g) == 0);
  tc_db_stat_table_guard g2;
  CHECK(tc_db_stat_table_guard_check(plain, &g2)
        == TC_DB_STAT_TABLE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(plain);

  /* Foreign ANALYZE: at least
     sqlite_stat1 appears (plus
     sqlite_stat4 on STAT4 builds, so
     the exact count is the build's,
     not this test's, to name), every
     table is one problem, and the
     claim survives close/reopen --
     it lives in the schema, not the
     connection. */
  sqlite3 *analysed = open_file(
    "/tmp/db42-stat-table-analysed.db",
    "CREATE TABLE t(x);"
    "CREATE INDEX t_x ON t(x);"
    "INSERT INTO t VALUES (1),(2),(3);"
    "ANALYZE;");
  CHECK(analysed != NULL);
  CHECK(tc_db_stat_table_guard_check(analysed, &g)
        == TC_DB_STAT_TABLE_GUARD_OK);
  CHECK(g.stat_tables >= 1);
  CHECK(tc_db_stat_table_guard_problems(&g)
        == g.stat_tables);
  long stamped = g.stat_tables;
  sqlite3_close(analysed);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db42-stat-table-analysed.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_stat_table_guard_check(again, &g)
        == TC_DB_STAT_TABLE_GUARD_OK);
  CHECK(g.stat_tables == stamped);
  CHECK(tc_db_stat_table_guard_problems(&g) == stamped);
  sqlite3_close(again);

  /* No schema at all: zero, not an
     error -- absence of the schema
     is the table guard's verdict. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_stat_table_guard_check(mem, &g)
        == TC_DB_STAT_TABLE_GUARD_OK);
  CHECK(g.stat_tables == 0);
  sqlite3_close(mem);

  if (fails) {
    printf("db-stat-table-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-stat-table-guard-ok\n");
  return 0;
}
