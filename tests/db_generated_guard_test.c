/* db generated guard module test (db-23): no canonical
   table may carry a generated/hidden column db.c never
   declared. PRAGMA table_info omits such columns, so
   the table guard cannot see them; table_xinfo's hidden
   flag (2 VIRTUAL, 3 STORED) is the evidence. An
   ordinary extra column is not this guard's verdict. */
#include <stdio.h>
#include <string.h>
#include "../src/db/generated_guard.h"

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
  tc_db_generated_guard g;

  /* Argument guards. */
  CHECK(tc_db_generated_guard_check(NULL, &g)
        == TC_DB_GENERATED_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_generated_guard_check(empty, NULL)
        == TC_DB_GENERATED_GUARD_EINVAL);
  CHECK(tc_db_generated_guard_problems(NULL) == -1);

  /* No tables at all: every table MISSING, not clean,
     and the pre-filled struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_generated_guard_check(empty, &g)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(g.agents == TC_DB_GENERATED_MISSING);
  CHECK(g.messages == TC_DB_GENERATED_MISSING);
  CHECK(tc_db_generated_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical five, ordinary columns only: clean, and a
     second audit agrees exactly (read-only). */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  CHECK(tc_db_generated_guard_check(good, &g)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(g.agents == TC_DB_GENERATED_CLEAN);
  CHECK(g.rooms == TC_DB_GENERATED_CLEAN);
  CHECK(g.members == TC_DB_GENERATED_CLEAN);
  CHECK(g.tasks == TC_DB_GENERATED_CLEAN);
  CHECK(g.messages == TC_DB_GENERATED_CLEAN);
  CHECK(tc_db_generated_guard_problems(&g) == 0);
  tc_db_generated_guard g2;
  CHECK(tc_db_generated_guard_check(good, &g2)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Words are not columns: a 'generated' default and an
     ordinary column named generated stay clean, as does
     an ordinary extra column (the table guard's facet). */
  sqlite3 *words = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "generated TEXT DEFAULT 'generated always');"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT);"
    "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
    "extra TEXT);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,body TEXT);");
  CHECK(words != NULL);
  CHECK(tc_db_generated_guard_check(words, &g)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(tc_db_generated_guard_problems(&g) == 0);
  sqlite3_close(words);

  /* Impostors table_info cannot see: VIRTUAL generated
     on agents/messages, STORED on tasks, a same-name
     view for rooms; members stays clean, so four
     problems. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT,"
    "shout TEXT GENERATED ALWAYS AS (upper(name)) VIRTUAL);"
    "CREATE VIEW rooms AS SELECT 1 AS id,'x' AS name;"
    "CREATE TABLE members(room_id INTEGER,agent_id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,task TEXT,"
    "task_len INTEGER GENERATED ALWAYS AS"
    " (length(task)) STORED);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,body TEXT,"
    "body_len INTEGER GENERATED ALWAYS AS"
    " (length(body)) VIRTUAL);");
  CHECK(bad != NULL);
  CHECK(tc_db_generated_guard_check(bad, &g)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(g.agents == TC_DB_GENERATED_WRONG);
  CHECK(g.rooms == TC_DB_GENERATED_WRONG);
  CHECK(g.members == TC_DB_GENERATED_CLEAN);
  CHECK(g.tasks == TC_DB_GENERATED_WRONG);
  CHECK(g.messages == TC_DB_GENERATED_WRONG);
  CHECK(tc_db_generated_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Case-insensitive canonical name: AGENTS with a
     generated column is judged, not read as missing;
     the other four are absent. */
  sqlite3 *upper = open_mem(
    "CREATE TABLE AGENTS(id INTEGER PRIMARY KEY,name TEXT,"
    "shout TEXT GENERATED ALWAYS AS (upper(name)));");
  CHECK(upper != NULL);
  CHECK(tc_db_generated_guard_check(upper, &g)
        == TC_DB_GENERATED_GUARD_OK);
  CHECK(g.agents == TC_DB_GENERATED_WRONG);
  CHECK(g.rooms == TC_DB_GENERATED_MISSING);
  CHECK(tc_db_generated_guard_problems(&g) == 5);
  sqlite3_close(upper);

  if (fails) {
    printf("db-generated-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-generated-guard-ok\n");
  return 0;
}
