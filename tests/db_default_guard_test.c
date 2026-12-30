/* db default guard module test (db-04): the six defaults db.c
   declares are PRESENT only on real tables declaring them
   exactly; a missing table reads MISSING, and a same-name view,
   no DEFAULT at all, a wrong literal, or a missing column
   reads WRONG. A table-less database reports all MISSING,
   not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/default_guard.h"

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
  tc_db_default_guard g;

  /* Argument guards. */
  CHECK(tc_db_default_guard_check(NULL, &g)
        == TC_DB_DEFAULT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_default_guard_check(empty, NULL)
        == TC_DB_DEFAULT_GUARD_EINVAL);
  CHECK(tc_db_default_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_default_guard_check(empty, &g)
        == TC_DB_DEFAULT_GUARD_OK);
  CHECK(g.agents_created == TC_DB_DEFAULT_MISSING);
  CHECK(g.rooms_created == TC_DB_DEFAULT_MISSING);
  CHECK(g.tasks_status == TC_DB_DEFAULT_MISSING);
  CHECK(g.tasks_created == TC_DB_DEFAULT_MISSING);
  CHECK(g.messages_created == TC_DB_DEFAULT_MISSING);
  CHECK(g.messages_reply_to == TC_DB_DEFAULT_MISSING);
  CHECK(tc_db_default_guard_problems(&g) == 6);
  sqlite3_close(empty);

  /* Exact db.c declarations, reply_to via its migration ALTER:
     all PRESENT, zero problems. */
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
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "ALTER TABLE messages ADD COLUMN reply_to INTEGER DEFAULT 0;");
  CHECK(good != NULL);
  CHECK(tc_db_default_guard_check(good, &g)
        == TC_DB_DEFAULT_GUARD_OK);
  CHECK(g.agents_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.rooms_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.tasks_status == TC_DB_DEFAULT_PRESENT);
  CHECK(g.tasks_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.messages_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.messages_reply_to == TC_DB_DEFAULT_PRESENT);
  CHECK(tc_db_default_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_default_guard g2;
  CHECK(tc_db_default_guard_check(good, &g2)
        == TC_DB_DEFAULT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors CREATE TABLE IF NOT EXISTS would keep: a view,
     tables with no DEFAULT at all (NULL timestamps/status),
     and a messages table still missing reply_to. */
  sqlite3 *bad = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS created;"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " name TEXT NOT NULL,topic TEXT NOT NULL,created TEXT);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " task TEXT NOT NULL,status TEXT,created TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " body TEXT NOT NULL,created TEXT);");
  CHECK(bad != NULL);
  CHECK(tc_db_default_guard_check(bad, &g)
        == TC_DB_DEFAULT_GUARD_OK);
  CHECK(g.agents_created == TC_DB_DEFAULT_WRONG);
  CHECK(g.rooms_created == TC_DB_DEFAULT_WRONG);
  CHECK(g.tasks_status == TC_DB_DEFAULT_WRONG);
  CHECK(g.tasks_created == TC_DB_DEFAULT_WRONG);
  CHECK(g.messages_created == TC_DB_DEFAULT_WRONG);
  CHECK(g.messages_reply_to == TC_DB_DEFAULT_WRONG);
  CHECK(tc_db_default_guard_problems(&g) == 6);
  sqlite3_close(bad);

  /* Wrong literals are WRONG, not close enough: CURRENT_DATE
     is not a timestamp, 'done' is not the assigned state, and
     reply_to defaulting to 1 would thread onto message 1. */
  sqlite3 *off = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    " created TEXT DEFAULT CURRENT_DATE);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " status TEXT DEFAULT 'done',"
    " created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " created TEXT DEFAULT CURRENT_TIMESTAMP,"
    " reply_to INTEGER DEFAULT 1);");
  CHECK(off != NULL);
  CHECK(tc_db_default_guard_check(off, &g)
        == TC_DB_DEFAULT_GUARD_OK);
  CHECK(g.agents_created == TC_DB_DEFAULT_WRONG);
  CHECK(g.rooms_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.tasks_status == TC_DB_DEFAULT_WRONG);
  CHECK(g.tasks_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.messages_created == TC_DB_DEFAULT_PRESENT);
  CHECK(g.messages_reply_to == TC_DB_DEFAULT_WRONG);
  CHECK(tc_db_default_guard_problems(&g) == 3);
  sqlite3_close(off);

  if (fails) { printf("db-default-guard FAIL %d\n", fails); return 1; }
  printf("db-default-guard-ok\n");
  return 0;
}
