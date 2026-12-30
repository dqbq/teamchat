/* db bidi-text guard test (db-62): no present
   TEXT value in agents/rooms/tasks/messages may
   hold a bidi embedding/override/isolate control
   U+202A..U+202E or U+2066..U+2069. Earlier
   facets pass one: 'alice'||char(8238)||'ecila'
   (U+202E RLO) is stored as text (db-48), is
   not '' (db-49), is valid UTF-8 (db-50), holds
   no NUL (db-51), no C0/DEL byte (db-52) and no
   C1 control (db-61); only this scan names the
   stored name that reorders itself on screen. */
#include <stdio.h>
#include <string.h>
#include "../src/db/bidi_text_guard_db62.h"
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
#define ALL(g, v) ((g).agents == TC_DB_BIDI_TEXT_##v \
  && (g).rooms == TC_DB_BIDI_TEXT_##v \
  && (g).tasks == TC_DB_BIDI_TEXT_##v \
  && (g).messages == TC_DB_BIDI_TEXT_##v)
int main(void) {
  tc_db_bidi_text_guard g;
  CHECK(tc_db_bidi_text_guard_check(NULL, &g)
        == TC_DB_BIDI_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_bidi_text_guard_check(empty, NULL)
        == TC_DB_BIDI_TEXT_GUARD_EINVAL);
  CHECK(tc_db_bidi_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_bidi_text_guard_check(empty, &g)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_bidi_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: all CLEAN, second audit agrees
     (read-only). Neighbours stay clean: U+2028/
     U+2029 separators, U+202F narrow NBSP,
     U+2065/U+206A under the E2 81 lead, ZWNJ/ZWJ
     (Bangla conjuncts) and LRM/RLM marks, Bangla
     text, tab/LF/CR, an empty status (db-49) and
     a NULL reply_to opener (db-13 legacy). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-62',"
    "'a'||char(8232)||'b'||char(8233)||char(8239));"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire bidi guard','');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'a'||char(8204)||'b'||char(8205)||'c'"
    "||char(8206)||char(8207)||char(8293)||char(8298)"
    "||CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT),NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_bidi_text_guard_check(good, &g)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_bidi_text_guard_problems(&g) == 0);
  tc_db_bidi_text_guard g2;
  CHECK(tc_db_bidi_text_guard_check(good, &g2)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Bidi rows other guards pass: RLO agent name,
     LRI room topic, LRE task status, PDI message
     body -- not NULL, distinct, stored as text,
     not '', valid UTF-8, no NUL, no C0/DEL byte,
     no C1 control, ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(8238)||'ecila','foreign');"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "char(8294)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire','done'||char(8234));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'x'||char(8297));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_bidi_text_guard_check(bad, &g)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_bidi_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/status (notnull/
     default), a blob holding the RLO triple
     (db-48), empty body (db-49), invalid UTF-8
     (db-50), a NUL body (db-51), an ESC body
     (db-52) and a CSI body (db-61) are not this
     guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-62','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'e280ae',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0),(1,1,char(0),NULL,0),"
    "(1,1,char(27)||'[31m',NULL,0),(1,1,char(155),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_bidi_text_guard_check(iso, &g)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_bidi_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_bidi_text_guard_check(odd, &g)
        == TC_DB_BIDI_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_BIDI_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_BIDI_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_BIDI_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-bidi-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-bidi-text-guard-ok\n");
  return 0;
}
