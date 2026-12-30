/* db extra-notnull guard test
   (db-45): no column db.c declares
   nullable may carry NOT NULL. The
   table guard ignores table_info's
   notnull column, the notnull guard
   scopes its four payload columns,
   the unique guard owns the name
   pair: the flag on the sixteen
   expected-nullable columns is
   evidence only this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/extra_notnull_guard_db45.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_mem(const char *schema) {
  sqlite3 *db = NULL;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK)
    return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err)
        != SQLITE_OK) {
    printf("schema error: %s\n",
           err ? err : "(none)");
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

static const char *CANONICAL =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER"
  " REFERENCES rooms(id),agent_id INTEGER"" REFERENCES agents(id),"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),""task TEXT NOT NULL,"
  "status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),""body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_extra_notnull_guard g;
  /* Argument guards. */
  CHECK(tc_db_extra_notnull_guard_check(NULL, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_extra_notnull_guard_check(empty, NULL)
        == TC_DB_EXTRA_NOTNULL_GUARD_EINVAL);
  CHECK(tc_db_extra_notnull_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_extra_notnull_guard_check(empty, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_NOTNULL_MISSING
        && g.rooms == TC_DB_EXTRA_NOTNULL_MISSING
        && g.members == TC_DB_EXTRA_NOTNULL_MISSING
        && g.tasks == TC_DB_EXTRA_NOTNULL_MISSING
        && g.messages == TC_DB_EXTRA_NOTNULL_MISSING);
  CHECK(tc_db_extra_notnull_guard_problems(&g) == 5);
  sqlite3_close(empty);
  /* Canonical schema exactly as db.c
     declares it: all CLEAN, and a
     second audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(tc_db_extra_notnull_guard_check(good, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.rooms == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.members == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.tasks == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.messages == TC_DB_EXTRA_NOTNULL_CLEAN);
  CHECK(tc_db_extra_notnull_guard_problems(&g) == 0);
  tc_db_extra_notnull_guard g2;
  CHECK(tc_db_extra_notnull_guard_check(good, &g2)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Impostors the other guards pass:
     extra NOT NULL on a members pk
     column, on messages.reply_to and
     on agents.created each flip only
     their own table to WRONG. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,""created TEXT NOT NULL"
    " DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE members(room_id INTEGER NOT NULL"
    " REFERENCES rooms(id),agent_id INTEGER"" REFERENCES agents(id),"
    "PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),""task TEXT NOT NULL,"
    "status TEXT DEFAULT 'assigned',"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),""body TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER NOT NULL DEFAULT 0);");
  CHECK(bad != NULL);
  CHECK(tc_db_extra_notnull_guard_check(bad, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_NOTNULL_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_NOTNULL_CLEAN);
  CHECK(g.members == TC_DB_EXTRA_NOTNULL_WRONG);
  CHECK(g.tasks == TC_DB_EXTRA_NOTNULL_CLEAN);
  CHECK(g.messages == TC_DB_EXTRA_NOTNULL_WRONG);
  CHECK(tc_db_extra_notnull_guard_problems(&g) == 3);
  sqlite3_close(bad);
  /* Facet isolation: declared NOT
     NULL columns gone nullable, an
     extra column, and a WITHOUT
     ROWID members (db-29's fault,
     its pk notnull flag implicit)
     are other guards' verdicts, not
     this one's. */
  sqlite3 *iso = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,""name TEXT,role TEXT,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,""extra TEXT NOT NULL);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,""name TEXT,topic TEXT,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE members(room_id INTEGER"
    " REFERENCES rooms(id),agent_id INTEGER"" REFERENCES agents(id),"
    "PRIMARY KEY(room_id,agent_id))"" WITHOUT ROWID;"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "task TEXT,status TEXT DEFAULT 'assigned',"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),""body TEXT,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0);");
  CHECK(iso != NULL);
  CHECK(tc_db_extra_notnull_guard_check(iso, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.rooms == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.members == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.tasks == TC_DB_EXTRA_NOTNULL_CLEAN
        && g.messages == TC_DB_EXTRA_NOTNULL_CLEAN);
  CHECK(tc_db_extra_notnull_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table missing an expected column
     cannot be proven nullable:
     WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"" 'x' AS created;"
    "CREATE TABLE members(room_id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_extra_notnull_guard_check(odd, &g)
        == TC_DB_EXTRA_NOTNULL_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_NOTNULL_WRONG);
  CHECK(g.members == TC_DB_EXTRA_NOTNULL_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_NOTNULL_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-extra-notnull-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-extra-notnull-guard-ok\n");
  return 0;
}
