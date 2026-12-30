/* db not-null guard module test (db-05): the four payload
   columns db.c declares NOT NULL are PRESENT only on real
   tables declaring them so; a missing table reads MISSING,
   and a same-name view, a nullable column, or a missing
   column reads WRONG. A table-less database reports all
   MISSING, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/notnull_guard.h"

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
  tc_db_notnull_guard g;

  /* Argument guards. */
  CHECK(tc_db_notnull_guard_check(NULL, &g)
        == TC_DB_NOTNULL_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_notnull_guard_check(empty, NULL)
        == TC_DB_NOTNULL_GUARD_EINVAL);
  CHECK(tc_db_notnull_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_notnull_guard_check(empty, &g)
        == TC_DB_NOTNULL_GUARD_OK);
  CHECK(g.agents_role == TC_DB_NOTNULL_MISSING);
  CHECK(g.rooms_topic == TC_DB_NOTNULL_MISSING);
  CHECK(g.tasks_task == TC_DB_NOTNULL_MISSING);
  CHECK(g.messages_body == TC_DB_NOTNULL_MISSING);
  CHECK(tc_db_notnull_guard_problems(&g) == 4);
  sqlite3_close(empty);

  /* Exact db.c declarations: all PRESENT, zero problems. */
  sqlite3 *good = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " room_id INTEGER,agent_id INTEGER,task TEXT NOT NULL,"
    " status TEXT DEFAULT 'assigned',"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " room_id INTEGER,agent_id INTEGER,body TEXT NOT NULL,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP,"
    " reply_to INTEGER DEFAULT 0);");
  CHECK(good != NULL);
  CHECK(tc_db_notnull_guard_check(good, &g)
        == TC_DB_NOTNULL_GUARD_OK);
  CHECK(g.agents_role == TC_DB_NOTNULL_PRESENT);
  CHECK(g.rooms_topic == TC_DB_NOTNULL_PRESENT);
  CHECK(g.tasks_task == TC_DB_NOTNULL_PRESENT);
  CHECK(g.messages_body == TC_DB_NOTNULL_PRESENT);
  CHECK(tc_db_notnull_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_notnull_guard g2;
  CHECK(tc_db_notnull_guard_check(good, &g2)
        == TC_DB_NOTNULL_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors CREATE TABLE IF NOT EXISTS would keep: a view,
     nullable payload columns (NULL topic/task land freely),
     and a messages table whose body column is absent. */
  sqlite3 *bad = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS role;"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,topic TEXT,created TEXT);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " task TEXT,status TEXT,created TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " created TEXT);");
  CHECK(bad != NULL);
  CHECK(tc_db_notnull_guard_check(bad, &g)
        == TC_DB_NOTNULL_GUARD_OK);
  CHECK(g.agents_role == TC_DB_NOTNULL_WRONG);
  CHECK(g.rooms_topic == TC_DB_NOTNULL_WRONG);
  CHECK(g.tasks_task == TC_DB_NOTNULL_WRONG);
  CHECK(g.messages_body == TC_DB_NOTNULL_WRONG);
  CHECK(tc_db_notnull_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Mixed database: verdicts are per column, one nullable
     payload does not taint the exact declarations beside it,
     and a CHECK constraint is not a NOT NULL declaration. */
  sqlite3 *mixed = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " role TEXT NOT NULL);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " topic TEXT NOT NULL);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " task TEXT CHECK(task IS NOT NULL));"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " body TEXT NOT NULL);");
  CHECK(mixed != NULL);
  CHECK(tc_db_notnull_guard_check(mixed, &g)
        == TC_DB_NOTNULL_GUARD_OK);
  CHECK(g.agents_role == TC_DB_NOTNULL_PRESENT);
  CHECK(g.rooms_topic == TC_DB_NOTNULL_PRESENT);
  CHECK(g.tasks_task == TC_DB_NOTNULL_WRONG);
  CHECK(g.messages_body == TC_DB_NOTNULL_PRESENT);
  CHECK(tc_db_notnull_guard_problems(&g) == 1);
  sqlite3_close(mixed);

  if (fails) { printf("db-notnull-guard FAIL %d\n", fails); return 1; }
  printf("db-notnull-guard-ok\n");
  return 0;
}
