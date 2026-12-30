/* db conflict guard module test (db-24): no
   canonical table may declare an ON CONFLICT
   clause db.c never declared. The clause lives
   only in the stored CREATE TABLE text -- no
   pragma lists it, and the unique guard's
   autoindex does not record it -- so the token
   pair outside literals, quoted identifiers and
   comments is the evidence. */
#include <stdio.h>
#include <string.h>
#include "../src/db/conflict_guard.h"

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
  tc_db_conflict_guard g;

  /* Argument guards. */
  CHECK(tc_db_conflict_guard_check(NULL, &g)
        == TC_DB_CONFLICT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_conflict_guard_check(empty, NULL)
        == TC_DB_CONFLICT_GUARD_EINVAL);
  CHECK(tc_db_conflict_guard_problems(NULL) == -1);

  /* No tables at all: every table MISSING, not clean,
     and the pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_conflict_guard_check(empty, &g)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(g.agents == TC_DB_CONFLICT_MISSING);
  CHECK(g.messages == TC_DB_CONFLICT_MISSING);
  CHECK(tc_db_conflict_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical five, no clause anywhere: clean, and a
     second audit agrees exactly (read-only). */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  CHECK(tc_db_conflict_guard_check(good, &g)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(g.agents == TC_DB_CONFLICT_CLEAN);
  CHECK(g.rooms == TC_DB_CONFLICT_CLEAN);
  CHECK(g.members == TC_DB_CONFLICT_CLEAN);
  CHECK(g.tasks == TC_DB_CONFLICT_CLEAN);
  CHECK(g.messages == TC_DB_CONFLICT_CLEAN);
  CHECK(tc_db_conflict_guard_problems(&g) == 0);
  tc_db_conflict_guard g2;
  CHECK(tc_db_conflict_guard_check(good, &g2)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Words are not clauses: the pair inside a default
     literal, a quoted "conflict" column, an
     on_conflict identifier and a comment all stay
     clean, as does either word on its own. */
  sqlite3 *words = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "role TEXT DEFAULT 'on conflict replace',"
    "\"conflict\" TEXT,on_conflict TEXT);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "topic TEXT DEFAULT 'on');"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "task TEXT /* on conflict ignore */);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT DEFAULT 'conflict');");
  CHECK(words != NULL);
  CHECK(tc_db_conflict_guard_check(words, &g)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(tc_db_conflict_guard_problems(&g) == 0);
  sqlite3_close(words);

  /* Impostors no pragma can see: REPLACE on the
     agents name UNIQUE, a same-name view for rooms,
     IGNORE on the members composite PRIMARY KEY,
     FAIL on the tasks id; messages stays clean, so
     four problems. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE ON CONFLICT REPLACE NOT NULL);"
    "CREATE VIEW rooms AS SELECT 1 AS id,'x' AS name;"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id,agent_id)"
    " ON CONFLICT IGNORE);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY"
    " ON CONFLICT FAIL,task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT);");
  CHECK(bad != NULL);
  CHECK(tc_db_conflict_guard_check(bad, &g)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(g.agents == TC_DB_CONFLICT_WRONG);
  CHECK(g.rooms == TC_DB_CONFLICT_WRONG);
  CHECK(g.members == TC_DB_CONFLICT_WRONG);
  CHECK(g.tasks == TC_DB_CONFLICT_WRONG);
  CHECK(g.messages == TC_DB_CONFLICT_CLEAN);
  CHECK(tc_db_conflict_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Case-insensitive name and keywords, comment
     between the pair: AGENTS with a lowercase
     on/comment/conflict clause is judged, not read
     as missing; the other four are absent. */
  sqlite3 *upper = open_mem(
    "CREATE TABLE AGENTS(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE on /*x*/ conflict ignore);");
  CHECK(upper != NULL);
  CHECK(tc_db_conflict_guard_check(upper, &g)
        == TC_DB_CONFLICT_GUARD_OK);
  CHECK(g.agents == TC_DB_CONFLICT_WRONG);
  CHECK(g.rooms == TC_DB_CONFLICT_MISSING);
  CHECK(tc_db_conflict_guard_problems(&g) == 5);
  sqlite3_close(upper);

  if (fails) {
    printf("db-conflict-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-conflict-guard-ok\n");
  return 0;
}
