/* db extra-default guard test
   (db-46): no column db.c declares
   default-free may carry a DEFAULT.
   The table guard ignores
   table_info's dflt_value, the
   default guard scopes its six
   declared columns: the field on
   the sixteen expected-default-free
   columns is evidence only this
   guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/extra_default_guard_db46.h"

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
  " REFERENCES rooms(id),agent_id INTEGER"
  " REFERENCES agents(id),"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "task TEXT NOT NULL,"
  "status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_extra_default_guard g;
  /* Argument guards. */
  CHECK(tc_db_extra_default_guard_check(NULL, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_extra_default_guard_check(empty, NULL)
        == TC_DB_EXTRA_DEFAULT_GUARD_EINVAL);
  CHECK(tc_db_extra_default_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_extra_default_guard_check(empty, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_DEFAULT_MISSING
        && g.rooms == TC_DB_EXTRA_DEFAULT_MISSING
        && g.members == TC_DB_EXTRA_DEFAULT_MISSING
        && g.tasks == TC_DB_EXTRA_DEFAULT_MISSING
        && g.messages == TC_DB_EXTRA_DEFAULT_MISSING);
  CHECK(tc_db_extra_default_guard_problems(&g) == 5);
  sqlite3_close(empty);
  /* Canonical schema exactly as db.c
     declares it: all CLEAN, and a
     second audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(tc_db_extra_default_guard_check(good, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.rooms == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.members == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.tasks == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.messages == TC_DB_EXTRA_DEFAULT_CLEAN);
  CHECK(tc_db_extra_default_guard_problems(&g) == 0);
  tc_db_extra_default_guard g2;
  CHECK(tc_db_extra_default_guard_check(good, &g2)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Impostors the other guards pass:
     an invented DEFAULT on a members
     pk column, on messages.body and
     a DEFAULT 'engineer' on
     agents.role each flip only their
     own table to WRONG. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,"
    "role TEXT NOT NULL DEFAULT 'engineer',"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE members(room_id INTEGER DEFAULT 1"
    " REFERENCES rooms(id),agent_id INTEGER"
    " REFERENCES agents(id),"
    "PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "task TEXT NOT NULL,"
    "status TEXT DEFAULT 'assigned',"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL DEFAULT '',"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0);");
  CHECK(bad != NULL);
  CHECK(tc_db_extra_default_guard_check(bad, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_DEFAULT_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_DEFAULT_CLEAN);
  CHECK(g.members == TC_DB_EXTRA_DEFAULT_WRONG);
  CHECK(g.tasks == TC_DB_EXTRA_DEFAULT_CLEAN);
  CHECK(g.messages == TC_DB_EXTRA_DEFAULT_WRONG);
  CHECK(tc_db_extra_default_guard_problems(&g) == 3);
  sqlite3_close(bad);
  /* Facet isolation: declared
     defaults changed or dropped, and
     an extra column carrying its own
     DEFAULT, are other guards'
     verdicts, not this one's. */
  sqlite3 *iso = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
    "created TEXT,extra TEXT DEFAULT 'x');"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    "created TEXT DEFAULT 'epoch');"
    "CREATE TABLE members(room_id INTEGER"
    " REFERENCES rooms(id),agent_id INTEGER"
    " REFERENCES agents(id),"
    "PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "task TEXT NOT NULL,status TEXT,"
    "created TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,created TEXT,"
    "reply_to INTEGER DEFAULT 9);");
  CHECK(iso != NULL);
  CHECK(tc_db_extra_default_guard_check(iso, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.rooms == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.members == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.tasks == TC_DB_EXTRA_DEFAULT_CLEAN
        && g.messages == TC_DB_EXTRA_DEFAULT_CLEAN);
  CHECK(tc_db_extra_default_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table missing an expected column
     cannot be proven default-free:
     WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"
    " 'x' AS name, 'y' AS role;"
    "CREATE TABLE members(room_id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_extra_default_guard_check(odd, &g)
        == TC_DB_EXTRA_DEFAULT_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_DEFAULT_WRONG);
  CHECK(g.members == TC_DB_EXTRA_DEFAULT_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_DEFAULT_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-extra-default-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-extra-default-guard-ok\n");
  return 0;
}
