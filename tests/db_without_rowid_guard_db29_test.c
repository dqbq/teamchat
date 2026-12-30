/* db without-rowid guard module test (db-29):
   no canonical table may declare WITHOUT ROWID,
   which db.c never declared. The option lives
   only in the stored CREATE TABLE text --
   table_info has no rowid-ness column -- so the
   consecutive token pair outside literals,
   quoted identifiers and comments is the
   evidence. */
#include <stdio.h>
#include <string.h>
#include "../src/db/without_rowid_guard_db29.h"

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
  "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "task TEXT NOT NULL,status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_without_rowid_guard g;

  /* Argument guards. */
  CHECK(tc_db_without_rowid_guard_check(NULL, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_without_rowid_guard_check(empty, NULL)
        == TC_DB_WITHOUT_ROWID_GUARD_EINVAL);
  CHECK(tc_db_without_rowid_guard_problems(NULL) == -1);

  /* No tables at all: every table MISSING, not clean,
     and the pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_without_rowid_guard_check(empty, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(g.agents == TC_DB_WITHOUT_ROWID_MISSING);
  CHECK(g.messages == TC_DB_WITHOUT_ROWID_MISSING);
  CHECK(tc_db_without_rowid_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical five, plain TEXT everywhere:
     clean, and a second audit agrees exactly
     (read-only). */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  CHECK(tc_db_without_rowid_guard_check(good, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(g.agents == TC_DB_WITHOUT_ROWID_CLEAN);
  CHECK(g.rooms == TC_DB_WITHOUT_ROWID_CLEAN);
  CHECK(g.members == TC_DB_WITHOUT_ROWID_CLEAN);
  CHECK(g.tasks == TC_DB_WITHOUT_ROWID_CLEAN);
  CHECK(g.messages == TC_DB_WITHOUT_ROWID_CLEAN);
  CHECK(tc_db_without_rowid_guard_problems(&g) == 0);
  tc_db_without_rowid_guard g2;
  CHECK(tc_db_without_rowid_guard_check(good, &g2)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Words are not the option: the pair inside a
     default literal, a quoted "without" column
     beside a rowid column, without_flag /
     rowid_flag identifiers, either word alone,
     and a comment all stay clean. */
  sqlite3 *words = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "role TEXT DEFAULT 'without rowid',"
    "\"without\" TEXT,rowid TEXT,"
    "without_flag TEXT,rowid_flag TEXT);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "topic TEXT DEFAULT 'without',"
    "note TEXT DEFAULT 'rowid');"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "task TEXT /* without rowid */);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "body TEXT DEFAULT 'without rowid');");
  CHECK(words != NULL);
  CHECK(tc_db_without_rowid_guard_check(words, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(tc_db_without_rowid_guard_problems(&g) == 0);
  sqlite3_close(words);

  /* Impostors no pragma can see: WITHOUT ROWID
     on agents, rooms, members and tasks (one
     with a comment between the words, which
     SQLite allows), a same-name view for
     messages, so five problems. */
  sqlite3 *bad = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL) WITHOUT ROWID;"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL) WITHOUT /*x*/ ROWID;"
    "CREATE TABLE members("
    "room_id INTEGER,agent_id INTEGER,"
    "PRIMARY KEY(room_id,agent_id)) WITHOUT ROWID;"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "task TEXT NOT NULL) WITHOUT ROWID;"
    "CREATE VIEW messages AS SELECT 1 AS id,'x' AS body;");
  CHECK(bad != NULL);
  CHECK(tc_db_without_rowid_guard_check(bad, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(g.agents == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(g.rooms == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(g.members == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(g.tasks == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(g.messages == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(tc_db_without_rowid_guard_problems(&g) == 5);
  sqlite3_close(bad);

  /* Case-insensitive name and option: AGENTS
     with a lowercase without rowid is judged,
     not read as missing; the other four are
     absent. */
  sqlite3 *upper = open_mem(
    "CREATE TABLE AGENTS(id integer primary key,"
    "name text unique not null) without rowid;");
  CHECK(upper != NULL);
  CHECK(tc_db_without_rowid_guard_check(upper, &g)
        == TC_DB_WITHOUT_ROWID_GUARD_OK);
  CHECK(g.agents == TC_DB_WITHOUT_ROWID_WRONG);
  CHECK(g.rooms == TC_DB_WITHOUT_ROWID_MISSING);
  CHECK(tc_db_without_rowid_guard_problems(&g) == 5);
  sqlite3_close(upper);

  if (fails) {
    printf("db-without-rowid-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-without-rowid-guard-ok\n");
  return 0;
}
