/* db nonpositive-id guard test
   (db-47): no canonical id may be
   NULL, zero or negative. Schema
   guards read declarations, the
   orphan audit joins on ids: a
   ghost parent under id 0/-1 joins
   clean, so id values are evidence
   only this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/nonpositive_id_guard_db47.h"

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
  tc_db_nonpositive_id_guard g;
  /* Argument guards. */
  CHECK(tc_db_nonpositive_id_guard_check(NULL, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_nonpositive_id_guard_check(empty, NULL)
        == TC_DB_NONPOSITIVE_ID_GUARD_EINVAL);
  CHECK(tc_db_nonpositive_id_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_nonpositive_id_guard_check(empty, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(g.agents == TC_DB_NONPOSITIVE_ID_MISSING
        && g.rooms == TC_DB_NONPOSITIVE_ID_MISSING
        && g.tasks == TC_DB_NONPOSITIVE_ID_MISSING
        && g.messages
            == TC_DB_NONPOSITIVE_ID_MISSING);
  CHECK(tc_db_nonpositive_id_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical schema with the rows
     db.c writes: all CLEAN, and a
     second audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role)"
    " VALUES('db-47','engineer');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'wire guard');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'hello');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nonpositive_id_guard_check(good, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(g.agents == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.rooms == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.tasks == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.messages == TC_DB_NONPOSITIVE_ID_CLEAN);
  CHECK(tc_db_nonpositive_id_guard_problems(&g) == 0);
  tc_db_nonpositive_id_guard g2;
  CHECK(tc_db_nonpositive_id_guard_check(good, &g2)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Ghost rows the other guards
     pass: agent -1, room 0, task -2
     and message 0 referencing them,
     so FK and orphan joins hit. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(id,name,role)"
    " VALUES(-1,'ghost','foreign');"
    "INSERT INTO rooms(id,name,topic)"
    " VALUES(0,'ghost-room','foreign');"
    "INSERT INTO members VALUES(0,-1);"
    "INSERT INTO tasks(id,room_id,agent_id,task)"
    " VALUES(-2,0,-1,'ghost task');"
    "INSERT INTO messages(id,room_id,agent_id,"
    "body) VALUES(0,0,-1,'ghost message');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nonpositive_id_guard_check(bad, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(g.agents == TC_DB_NONPOSITIVE_ID_WRONG
        && g.rooms == TC_DB_NONPOSITIVE_ID_WRONG
        && g.tasks == TC_DB_NONPOSITIVE_ID_WRONG
        && g.messages == TC_DB_NONPOSITIVE_ID_WRONG);
  CHECK(tc_db_nonpositive_id_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: a member
     reference to absent parents and
     a negative reply_to are the
     orphan audit's verdicts, not
     this one's, while ids stay
     positive. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role)"
    " VALUES('db-47','engineer');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(-9,-8);"
    "INSERT INTO messages(room_id,agent_id,"
    "body,reply_to) VALUES(1,1,'hi',-5);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nonpositive_id_guard_check(iso, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(g.agents == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.rooms == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.tasks == TC_DB_NONPOSITIVE_ID_CLEAN
        && g.messages == TC_DB_NONPOSITIVE_ID_CLEAN);
  CHECK(tc_db_nonpositive_id_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table with no id column cannot
     be proven positive-id clean:
     WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"
    " 'x' AS name, 'y' AS role;"
    "CREATE TABLE rooms(name TEXT);");
  CHECK(odd != NULL);
  CHECK(tc_db_nonpositive_id_guard_check(odd, &g)
        == TC_DB_NONPOSITIVE_ID_GUARD_OK);
  CHECK(g.agents == TC_DB_NONPOSITIVE_ID_WRONG);
  CHECK(g.rooms == TC_DB_NONPOSITIVE_ID_WRONG);
  CHECK(g.tasks == TC_DB_NONPOSITIVE_ID_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-nonpositive-id-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-nonpositive-id-guard-ok\n");
  return 0;
}
