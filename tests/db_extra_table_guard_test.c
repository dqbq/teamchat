/* db extra-table guard module test (db-21): zero
   persistent tables beyond the canonical five is the
   only clean state; every extra table in sqlite_master
   counts one problem. A TEMP table is per-connection
   and invisible here, SQLite's own sqlite_sequence is
   internal bookkeeping and excluded, canonical names
   match case-insensitively, and a table-less database
   reports zero, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/extra_table_guard.h"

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

static const char *TABLES =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT);"
  "CREATE TABLE members(room_id INTEGER,agent_id INTEGER);"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,task TEXT);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,body TEXT);";

int main(void) {
  tc_db_extra_table_guard g;

  /* Argument guards. */
  CHECK(tc_db_extra_table_guard_check(NULL, &g)
        == TC_DB_EXTRA_TABLE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_extra_table_guard_check(empty, NULL)
        == TC_DB_EXTRA_TABLE_GUARD_EINVAL);
  CHECK(tc_db_extra_table_guard_problems(NULL) == -1);

  /* No tables at all: zero extra, not an error, and the
     pre-filled struct carries no stale count. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_extra_table_guard_check(empty, &g)
        == TC_DB_EXTRA_TABLE_GUARD_OK);
  CHECK(g.tables == 0);
  CHECK(tc_db_extra_table_guard_problems(&g) == 0);
  sqlite3_close(empty);

  /* Canonical five, no extras: clean. A TEMP table lives
     in this connection's temp schema only and must not
     taint the persistent-schema verdict. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(good,
    "CREATE TEMP TABLE scratch(body TEXT);",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_extra_table_guard_check(good, &g)
        == TC_DB_EXTRA_TABLE_GUARD_OK);
  CHECK(g.tables == 0);
  CHECK(tc_db_extra_table_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same count. */
  tc_db_extra_table_guard g2;
  CHECK(tc_db_extra_table_guard_check(good, &g2)
        == TC_DB_EXTRA_TABLE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors every facet guard would pass: a shadow copy
     of messages plus a staging table -- two extra tables,
     two problems. */
  sqlite3 *bad = open_mem(TABLES);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "CREATE TABLE message_shadow(id INTEGER,body TEXT);"
    "CREATE TABLE staging(body TEXT);",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_extra_table_guard_check(bad, &g)
        == TC_DB_EXTRA_TABLE_GUARD_OK);
  CHECK(g.tables == 2);
  CHECK(tc_db_extra_table_guard_problems(&g) == 2);
  sqlite3_close(bad);

  /* Canonical names resolve case-insensitively in SQLite,
     so AGENTS is the canonical table, not an extra; and
     sqlite_sequence, minted by an AUTOINCREMENT column,
     is SQLite's own bookkeeping, never an extra table. */
  sqlite3 *cased = open_mem(
    "CREATE TABLE AGENTS(id INTEGER PRIMARY KEY"
    " AUTOINCREMENT,name TEXT);"
    "CREATE TABLE Rooms(id INTEGER PRIMARY KEY,name TEXT);");
  CHECK(cased != NULL);
  CHECK(tc_db_extra_table_guard_check(cased, &g)
        == TC_DB_EXTRA_TABLE_GUARD_OK);
  CHECK(g.tables == 0);
  CHECK(tc_db_extra_table_guard_problems(&g) == 0);
  sqlite3_close(cased);

  if (fails) { printf("db-extra-table-guard FAIL %d\n", fails); return 1; }
  printf("db-extra-table-guard-ok\n");
  return 0;
}
