/* db view guard module test (db-20): zero persistent
   views is the only clean state; every view in
   sqlite_master counts one problem, including one
   squatting a canonical table name and one carrying an
   INSTEAD OF trigger. A TEMP view is per-connection and
   invisible here; a table-less database reports zero,
   not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/view_guard.h"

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
  tc_db_view_guard g;

  /* Argument guards. */
  CHECK(tc_db_view_guard_check(NULL, &g)
        == TC_DB_VIEW_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_view_guard_check(empty, NULL)
        == TC_DB_VIEW_GUARD_EINVAL);
  CHECK(tc_db_view_guard_problems(NULL) == -1);

  /* No tables at all: zero views, not an error, and the
     pre-filled struct carries no stale count. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_view_guard_check(empty, &g)
        == TC_DB_VIEW_GUARD_OK);
  CHECK(g.views == 0);
  CHECK(tc_db_view_guard_problems(&g) == 0);
  sqlite3_close(empty);

  /* Canonical tables, no views: clean. A TEMP view lives
     in this connection's temp schema only and must not
     taint the persistent-schema verdict. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(good,
    "CREATE TEMP VIEW scratch_feed AS SELECT body FROM messages;",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_view_guard_check(good, &g)
        == TC_DB_VIEW_GUARD_OK);
  CHECK(g.views == 0);
  CHECK(tc_db_view_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same count. */
  tc_db_view_guard g2;
  CHECK(tc_db_view_guard_check(good, &g2)
        == TC_DB_VIEW_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors every facet guard would pass: a feed view
     re-exporting message bodies with an INSTEAD OF trigger
     hung on it (invisible to the trigger guard, which
     audits canonical tables only), plus a second plain
     view -- two views, two problems. */
  sqlite3 *bad = open_mem(TABLES);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "CREATE VIEW message_feed AS SELECT id,body FROM messages;"
    "CREATE TRIGGER feed_ins INSTEAD OF INSERT ON message_feed"
    " BEGIN INSERT INTO messages(body) VALUES('x'); END;"
    "CREATE VIEW room_feed AS SELECT id,name FROM rooms;",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_view_guard_check(bad, &g)
        == TC_DB_VIEW_GUARD_OK);
  CHECK(g.views == 2);
  CHECK(tc_db_view_guard_problems(&g) == 2);
  sqlite3_close(bad);

  /* A view squatting a canonical name counts too: the
     table guard names that fault, this guard must not
     read the same database as view-clean. */
  sqlite3 *squat = open_mem(
    "CREATE VIEW tasks AS SELECT 1 AS id,'x' AS task;");
  CHECK(squat != NULL);
  CHECK(tc_db_view_guard_check(squat, &g)
        == TC_DB_VIEW_GUARD_OK);
  CHECK(g.views == 1);
  CHECK(tc_db_view_guard_problems(&g) == 1);
  sqlite3_close(squat);

  if (fails) { printf("db-view-guard FAIL %d\n", fails); return 1; }
  printf("db-view-guard-ok\n");
  return 0;
}
