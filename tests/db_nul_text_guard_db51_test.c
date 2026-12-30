/* db nul-text guard test (db-51): no present TEXT
   value in agents/rooms/tasks/messages may hold a
   NUL byte. 'alice'||char(0)||'x' is stored as
   text (db-48), is not '' (db-49) and U+0000 is
   valid UTF-8 (db-50), so only a byte-length
   scan names it; C-string readers truncate it. */
#include <stdio.h>
#include <string.h>
#include "../src/db/nul_text_guard_db51.h"
static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)
static sqlite3 *open_mem(const char *schema) {
  sqlite3 *db = NULL;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err) != SQLITE_OK) {
    printf("schema error: %s\n", err ? err : "(none)");
    sqlite3_close(db); return NULL;
  }
  return db;
}
static const char *CANONICAL =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,"
  "role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,"
  "topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),task TEXT NOT NULL,"
  "status TEXT DEFAULT 'assigned',created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,reply_to INTEGER DEFAULT 0);";
#define ALL(g, v) ((g).agents == TC_DB_NUL_TEXT_##v \
  && (g).rooms == TC_DB_NUL_TEXT_##v \
  && (g).tasks == TC_DB_NUL_TEXT_##v \
  && (g).messages == TC_DB_NUL_TEXT_##v)
int main(void) {
  tc_db_nul_text_guard g;
  CHECK(tc_db_nul_text_guard_check(NULL, &g)
        == TC_DB_NUL_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_nul_text_guard_check(empty, NULL)
        == TC_DB_NUL_TEXT_GUARD_EINVAL);
  CHECK(tc_db_nul_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_nul_text_guard_check(empty, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_nul_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows db.c writes: all CLEAN, second audit
     agrees (read-only). A literal %00 (what the form
     decoder stores), multibyte text and empty status
     ('' is db-49's verdict) stay clean. */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-51','%00 literal');"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire nul guard','');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nul_text_guard_check(good, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_nul_text_guard_problems(&g) == 0);
  tc_db_nul_text_guard g2;
  CHECK(tc_db_nul_text_guard_check(good, &g2)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* NUL rows other guards pass: embedded agent name,
     leading-NUL room topic, trailing-NUL task status,
     sole-NUL body -- not NULL, distinct, stored as
     text, not '', valid UTF-8, ids/references exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(0)||'x','foreign');"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "char(0)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire','done'||char(0));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,char(0));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nul_text_guard_check(bad, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_nul_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* The collapse shape: two stored names differing
     only past a NUL are unique in SQLite yet one
     identity to every C-string reader. */
  sqlite3 *pair = open_mem(CANONICAL);
  CHECK(pair != NULL);
  CHECK(sqlite3_exec(pair,
    "INSERT INTO agents(name,role) VALUES"
    "('alice'||char(0)||'x','a'),('alice'||char(0)||'y','b');"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task) VALUES(1,1,'pair');"
    "INSERT INTO messages(room_id,agent_id,body) VALUES(1,1,'ok');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nul_text_guard_check(pair, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_NUL_TEXT_WRONG
        && g.rooms == TC_DB_NUL_TEXT_CLEAN
        && g.tasks == TC_DB_NUL_TEXT_CLEAN
        && g.messages == TC_DB_NUL_TEXT_CLEAN);
  CHECK(tc_db_nul_text_guard_problems(&g) == 1);
  sqlite3_close(pair);
  /* Facet isolation: NULL created/status (notnull/
     default), blob body holding a NUL byte (db-48),
     empty body (db-49), invalid UTF-8 with no NUL
     (db-50) are not this guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-51','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'610062',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_nul_text_guard_check(iso, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_nul_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_nul_text_guard_check(odd, &g)
        == TC_DB_NUL_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_NUL_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_NUL_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_NUL_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-nul-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-nul-text-guard-ok\n");
  return 0;
}
