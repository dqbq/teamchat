/* db strict guard module test (db-26): no
   canonical table may declare the STRICT table
   option, which db.c never declared. The option
   lives only in the stored CREATE TABLE text --
   no pragma lists it, and every canonical column
   type is a legal STRICT type -- so the token
   outside literals, quoted identifiers and
   comments is the evidence. */
#include <stdio.h>
#include <string.h>
#include "../src/db/strict_guard.h"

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
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT"
  " UNIQUE NOT NULL,role TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT"
  " UNIQUE NOT NULL,topic TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,room_id INTEGER,"
  "agent_id INTEGER,task TEXT NOT NULL,"
  "status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER,agent_id INTEGER,body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_strict_guard g;

  /* Argument guards. */
  CHECK(tc_db_strict_guard_check(NULL, &g)
        == TC_DB_STRICT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_strict_guard_check(empty, NULL)
        == TC_DB_STRICT_GUARD_EINVAL);
  CHECK(tc_db_strict_guard_problems(NULL) == -1);

  /* No tables at all: every table MISSING, not clean,
     and the pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_strict_guard_check(empty, &g)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(g.agents == TC_DB_STRICT_MISSING);
  CHECK(g.messages == TC_DB_STRICT_MISSING);
  CHECK(tc_db_strict_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical five, no option anywhere: clean, and a
     second audit agrees exactly (read-only). */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  CHECK(tc_db_strict_guard_check(good, &g)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(g.agents == TC_DB_STRICT_CLEAN);
  CHECK(g.rooms == TC_DB_STRICT_CLEAN);
  CHECK(g.members == TC_DB_STRICT_CLEAN);
  CHECK(g.tasks == TC_DB_STRICT_CLEAN);
  CHECK(g.messages == TC_DB_STRICT_CLEAN);
  CHECK(tc_db_strict_guard_problems(&g) == 0);
  tc_db_strict_guard g2;
  CHECK(tc_db_strict_guard_check(good, &g2)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Words are not the option: it inside a default
     literal, a quoted "strict" column, a
     strict_flag identifier and a comment all
     stay clean. */
  sqlite3 *words = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "role TEXT DEFAULT 'strict',"
    "\"strict\" TEXT,strict_flag TEXT);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "topic TEXT DEFAULT 'x');"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "task TEXT /* strict */);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT DEFAULT 'strict');");
  CHECK(words != NULL);
  CHECK(tc_db_strict_guard_check(words, &g)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(tc_db_strict_guard_problems(&g) == 0);
  sqlite3_close(words);

  /* Impostors no pragma can see: STRICT on agents,
     rooms, members and tasks, a same-name view for
     messages, so five problems. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL) STRICT;"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL) STRICT;"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,PRIMARY KEY(room_id,agent_id))"
    " STRICT;"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "task TEXT) STRICT;"
    "CREATE VIEW messages AS SELECT 1 AS id,'x' AS body;");
  CHECK(bad != NULL);
  CHECK(tc_db_strict_guard_check(bad, &g)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(g.agents == TC_DB_STRICT_WRONG);
  CHECK(g.rooms == TC_DB_STRICT_WRONG);
  CHECK(g.members == TC_DB_STRICT_WRONG);
  CHECK(g.tasks == TC_DB_STRICT_WRONG);
  CHECK(g.messages == TC_DB_STRICT_WRONG);
  CHECK(tc_db_strict_guard_problems(&g) == 5);
  sqlite3_close(bad);

  /* Case-insensitive name and option: AGENTS with a
     lowercase strict is judged, not read as
     missing; the other four are absent. */
  sqlite3 *upper = open_mem(
    "CREATE TABLE AGENTS(id integer primary key,"
    "name text) strict;");
  CHECK(upper != NULL);
  CHECK(tc_db_strict_guard_check(upper, &g)
        == TC_DB_STRICT_GUARD_OK);
  CHECK(g.agents == TC_DB_STRICT_WRONG);
  CHECK(g.rooms == TC_DB_STRICT_MISSING);
  CHECK(tc_db_strict_guard_problems(&g) == 5);
  sqlite3_close(upper);

  if (fails) {
    printf("db-strict-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-strict-guard-ok\n");
  return 0;
}
