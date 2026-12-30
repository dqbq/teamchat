/* db unique guard module test (db-03): agents.name and
   rooms.name are PRESENT only as real tables declaring
   name TEXT UNIQUE NOT NULL exactly; a missing table reads
   MISSING, and a same-name view, no UNIQUE at all, UNIQUE
   without NOT NULL (repeated NULLs still allowed), a separate
   CREATE UNIQUE INDEX, UNIQUE on the wrong column, a
   composite UNIQUE, a NOCASE name, or an extra UNIQUE beside
   name reads WRONG. A table-less database reports all
   MISSING, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/unique_guard.h"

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
  tc_db_unique_guard g;

  /* Argument guards. */
  CHECK(tc_db_unique_guard_check(NULL, &g)
        == TC_DB_UNIQUE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_unique_guard_check(empty, NULL)
        == TC_DB_UNIQUE_GUARD_EINVAL);
  CHECK(tc_db_unique_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_unique_guard_check(empty, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_MISSING);
  CHECK(g.rooms_name == TC_DB_UNIQUE_MISSING);
  CHECK(tc_db_unique_guard_problems(&g) == 2);
  sqlite3_close(empty);

  /* Exact db.c declarations: all PRESENT, zero problems. */
  sqlite3 *good = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);");
  CHECK(good != NULL);
  CHECK(tc_db_unique_guard_check(good, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_PRESENT);
  CHECK(g.rooms_name == TC_DB_UNIQUE_PRESENT);
  CHECK(tc_db_unique_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_unique_guard g2;
  CHECK(tc_db_unique_guard_check(good, &g2)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors CREATE TABLE IF NOT EXISTS would keep: a view,
     and a table whose name carries no UNIQUE at all, so
     duplicate agent names land freely. */
  sqlite3 *bad = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name;"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,topic TEXT NOT NULL);");
  CHECK(bad != NULL);
  CHECK(tc_db_unique_guard_check(bad, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_WRONG);
  CHECK(g.rooms_name == TC_DB_UNIQUE_WRONG);
  CHECK(tc_db_unique_guard_problems(&g) == 2);
  sqlite3_close(bad);

  /* Near misses are WRONG, not close enough: UNIQUE without
     NOT NULL (SQLite lets NULL names repeat), and a separate
     CREATE UNIQUE INDEX that can be dropped on its own. */
  sqlite3 *off = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE,role TEXT NOT NULL);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,topic TEXT NOT NULL);"
    "CREATE UNIQUE INDEX idx_rooms_name ON rooms(name);");
  CHECK(off != NULL);
  CHECK(tc_db_unique_guard_check(off, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_WRONG);
  CHECK(g.rooms_name == TC_DB_UNIQUE_WRONG);
  sqlite3_close(off);

  /* Wrong-column and composite UNIQUE: the constraint exists
     but does not make name itself an identity. */
  sqlite3 *wrong_col = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,role TEXT UNIQUE NOT NULL);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,topic TEXT NOT NULL,"
    " UNIQUE(name,topic));");
  CHECK(wrong_col != NULL);
  CHECK(tc_db_unique_guard_check(wrong_col, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_WRONG);
  CHECK(g.rooms_name == TC_DB_UNIQUE_WRONG);
  sqlite3_close(wrong_col);

  /* NOCASE collation changes which names collide, and an
     extra UNIQUE beside name is a constraint db.c never
     declared: both WRONG. */
  sqlite3 *extra = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " name TEXT COLLATE NOCASE UNIQUE NOT NULL,"
    " role TEXT NOT NULL);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE NOT NULL,topic TEXT UNIQUE NOT NULL);");
  CHECK(extra != NULL);
  CHECK(tc_db_unique_guard_check(extra, &g)
        == TC_DB_UNIQUE_GUARD_OK);
  CHECK(g.agents_name == TC_DB_UNIQUE_WRONG);
  CHECK(g.rooms_name == TC_DB_UNIQUE_WRONG);
  CHECK(tc_db_unique_guard_problems(&g) == 2);
  sqlite3_close(extra);

  if (fails) { printf("db-unique-guard FAIL %d\n", fails); return 1; }
  printf("db-unique-guard-ok\n");
  return 0;
}
