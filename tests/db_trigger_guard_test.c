/* db trigger guard module test (db-18): canonical tables
   are CLEAN only as real tables carrying zero persistent
   triggers; a missing table reads MISSING, and a same-name
   view or any trigger on the table reads WRONG. A trigger
   on an unrelated table does not taint the verdicts, and
   a table-less database reports all MISSING, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/trigger_guard.h"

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
  tc_db_trigger_guard g;

  /* Argument guards. */
  CHECK(tc_db_trigger_guard_check(NULL, &g)
        == TC_DB_TRIGGER_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_trigger_guard_check(empty, NULL)
        == TC_DB_TRIGGER_GUARD_EINVAL);
  CHECK(tc_db_trigger_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_trigger_guard_check(empty, &g)
        == TC_DB_TRIGGER_GUARD_OK);
  CHECK(g.agents == TC_DB_TRIGGER_MISSING);
  CHECK(g.rooms == TC_DB_TRIGGER_MISSING);
  CHECK(g.members == TC_DB_TRIGGER_MISSING);
  CHECK(g.tasks == TC_DB_TRIGGER_MISSING);
  CHECK(g.messages == TC_DB_TRIGGER_MISSING);
  CHECK(tc_db_trigger_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical tables, no triggers: all CLEAN, zero problems.
     A trigger on an unrelated table is not this guard's
     concern and must not taint the verdicts. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(good,
    "CREATE TABLE scratch(id INTEGER PRIMARY KEY);"
    "CREATE TRIGGER scratch_trg AFTER INSERT ON scratch"
    " BEGIN SELECT 1; END;", NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_trigger_guard_check(good, &g)
        == TC_DB_TRIGGER_GUARD_OK);
  CHECK(g.agents == TC_DB_TRIGGER_CLEAN);
  CHECK(g.rooms == TC_DB_TRIGGER_CLEAN);
  CHECK(g.members == TC_DB_TRIGGER_CLEAN);
  CHECK(g.tasks == TC_DB_TRIGGER_CLEAN);
  CHECK(g.messages == TC_DB_TRIGGER_CLEAN);
  CHECK(tc_db_trigger_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_trigger_guard g2;
  CHECK(tc_db_trigger_guard_check(good, &g2)
        == TC_DB_TRIGGER_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors every facet guard would pass: triggers that
     rewrite rows after insert (two on messages still count
     as one problem table), one created with an upper-case
     table name, and a tasks view whose INSTEAD OF trigger
     can intercept writes. */
  sqlite3 *bad = open_mem(TABLES);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "CREATE TRIGGER rooms_trg AFTER INSERT ON ROOMS"
    " BEGIN UPDATE rooms SET name='x' WHERE id=NEW.id; END;"
    "CREATE TRIGGER msg_trg AFTER INSERT ON messages"
    " BEGIN UPDATE messages SET body='x' WHERE id=NEW.id; END;"
    "CREATE TRIGGER msg_trg2 BEFORE DELETE ON messages"
    " BEGIN SELECT RAISE(ABORT,'no'); END;"
    "DROP TABLE tasks;"
    "CREATE VIEW tasks AS SELECT 1 AS id,'x' AS task;",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_trigger_guard_check(bad, &g)
        == TC_DB_TRIGGER_GUARD_OK);
  CHECK(g.agents == TC_DB_TRIGGER_CLEAN);
  CHECK(g.rooms == TC_DB_TRIGGER_WRONG);
  CHECK(g.members == TC_DB_TRIGGER_CLEAN);
  CHECK(g.tasks == TC_DB_TRIGGER_WRONG);
  CHECK(g.messages == TC_DB_TRIGGER_WRONG);
  CHECK(tc_db_trigger_guard_problems(&g) == 3);
  sqlite3_close(bad);

  if (fails) { printf("db-trigger-guard FAIL %d\n", fails); return 1; }
  printf("db-trigger-guard-ok\n");
  return 0;
}
