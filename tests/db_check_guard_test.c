/* db check guard module test (db-22): no canonical
   table may declare a CHECK constraint db.c never
   created. A bare CHECK token in the stored CREATE
   TABLE text is the constraint; 'check' in a string
   literal, "check" as a quoted name, check_count as an
   identifier, and the word in a comment are not. */
#include <stdio.h>
#include <string.h>
#include "../src/db/check_guard.h"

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
  tc_db_check_guard g;

  /* Argument guards. */
  CHECK(tc_db_check_guard_check(NULL, &g)
        == TC_DB_CHECK_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_check_guard_check(empty, NULL)
        == TC_DB_CHECK_GUARD_EINVAL);
  CHECK(tc_db_check_guard_problems(NULL) == -1);

  /* No tables at all: every table MISSING (the table
     guard's absence verdict, not a clean bill), and the
     pre-filled struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_check_guard_check(empty, &g)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(g.agents == TC_DB_CHECK_MISSING);
  CHECK(g.messages == TC_DB_CHECK_MISSING);
  CHECK(tc_db_check_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical five, no CHECK anywhere: clean. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  CHECK(tc_db_check_guard_check(good, &g)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(g.agents == TC_DB_CHECK_CLEAN);
  CHECK(g.rooms == TC_DB_CHECK_CLEAN);
  CHECK(g.members == TC_DB_CHECK_CLEAN);
  CHECK(g.tasks == TC_DB_CHECK_CLEAN);
  CHECK(g.messages == TC_DB_CHECK_CLEAN);
  CHECK(tc_db_check_guard_problems(&g) == 0);
  /* Read-only: a second audit agrees exactly. */
  tc_db_check_guard g2;
  CHECK(tc_db_check_guard_check(good, &g2)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* The word check without a constraint: a string
     default (with an escaped quote), a quoted "check"
     column, check_count/unchecked identifiers, and a
     comment. None of these may taint the verdict. */
  sqlite3 *words = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "\"check\" TEXT DEFAULT 'it''s a check');"
    "CREATE TABLE rooms(id INTEGER /* check */,name TEXT"
    " DEFAULT 'check');"
    "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
    "check_count INTEGER,unchecked TEXT);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "status TEXT DEFAULT 'checked');"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT DEFAULT 'please check');");
  CHECK(words != NULL);
  CHECK(tc_db_check_guard_check(words, &g)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(tc_db_check_guard_problems(&g) == 0);
  sqlite3_close(words);

  /* Impostors every facet guard would pass: column-level,
     table-level, named-constraint and lowercase CHECKs on
     four tables; members stays clean, so four problems. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT,"
    "CONSTRAINT named CHECK(length(name) > 0));"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT check(length(name) < 100));"
    "CREATE TABLE members(room_id INTEGER,agent_id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,status TEXT,"
    "CHECK(status IN ('assigned','done')));"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT CHECK(length(body) <= 5));");
  CHECK(bad != NULL);
  CHECK(tc_db_check_guard_check(bad, &g)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(g.agents == TC_DB_CHECK_WRONG);
  CHECK(g.rooms == TC_DB_CHECK_WRONG);
  CHECK(g.members == TC_DB_CHECK_CLEAN);
  CHECK(g.tasks == TC_DB_CHECK_WRONG);
  CHECK(g.messages == TC_DB_CHECK_WRONG);
  CHECK(tc_db_check_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Canonical names resolve case-insensitively: AGENTS
     with a CHECK is WRONG, not missing, and a clean
     Rooms is CLEAN. A view squatting a canonical name
     is WRONG whatever its SELECT says. */
  sqlite3 *cased = open_mem(
    "CREATE TABLE AGENTS(id INTEGER PRIMARY KEY,"
    "name TEXT CHECK(name <> ''));"
    "CREATE TABLE Rooms(id INTEGER PRIMARY KEY,name TEXT);"
    "CREATE VIEW messages AS SELECT 1 AS id;");
  CHECK(cased != NULL);
  CHECK(tc_db_check_guard_check(cased, &g)
        == TC_DB_CHECK_GUARD_OK);
  CHECK(g.agents == TC_DB_CHECK_WRONG);
  CHECK(g.rooms == TC_DB_CHECK_CLEAN);
  CHECK(g.messages == TC_DB_CHECK_WRONG);
  CHECK(g.members == TC_DB_CHECK_MISSING);
  CHECK(tc_db_check_guard_problems(&g) == 4);
  sqlite3_close(cased);

  if (fails) { printf("db-check-guard FAIL %d\n", fails); return 1; }
  printf("db-check-guard-ok\n");
  return 0;
}
