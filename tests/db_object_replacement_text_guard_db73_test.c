/* db object-replacement-text
   guard test (db-73): no present
   TEXT value in agents/rooms/
   tasks/messages may hold an
   object replacement U+FFFC.
   Earlier facets pass one:
   'alice'||char(65532) is stored
   as text (db-48), is not ''
   (db-49), is valid UTF-8
   (db-50), holds no NUL (db-51),
   no C0/DEL byte (db-52), no C1
   control (db-61), no bidi
   control (db-62), no Tags
   character (db-63), no
   noncharacter (db-64), no
   private-use code point (db-65),
   no zero-width format character
   (db-66), no separator (db-67),
   no replacement character
   (db-69), no invisible operator
   (db-71) and no deprecated
   format character (db-72);
   only this scan names it. Held
   db-68/db-70 not duplicated. */
#include <stdio.h>
#include <string.h>
#include "../src/db/object_replacement_text_guard_db73.h"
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
#define ALL(g, v) ((g).agents == TC_DB_OBJECT_REPLACEMENT_TEXT_##v \
  && (g).rooms == TC_DB_OBJECT_REPLACEMENT_TEXT_##v \
  && (g).tasks == TC_DB_OBJECT_REPLACEMENT_TEXT_##v \
  && (g).messages == TC_DB_OBJECT_REPLACEMENT_TEXT_##v)
int main(void) {
  tc_db_object_replacement_text_guard g;
  CHECK(tc_db_object_replacement_text_guard_check(NULL, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_object_replacement_text_guard_check(empty, NULL)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_EINVAL);
  CHECK(tc_db_object_replacement_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_object_replacement_text_guard_check(empty, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_object_replacement_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: all CLEAN, second audit agrees
     (read-only). Neighbours stay clean: U+FFFB
     annotation (held db-68), U+FFFD
     replacement (db-69), U+20AC euro sign,
     U+00A0 no-break space, an emoji, Bangla
     text, an empty status (db-49) and a NULL
     reply_to opener (db-13 legacy). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-73',"
    "'a'||char(65531)||char(65533)||'b');"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "'upgrade'||char(8364)||char(160));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire deprecated format guard','');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'a'||char(128512)"
    "||CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT),NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_object_replacement_text_guard_check(good, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_object_replacement_text_guard_problems(&g) == 0);
  tc_db_object_replacement_text_guard g2;
  CHECK(tc_db_object_replacement_text_guard_check(good, &g2)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Object-replacement rows other guards
     pass: U+FFFC across the tables
     -- agent name, agent role, room name,
     room topic, task text and task status,
     plus twice in a message body -- not
     NULL, distinct, stored as text, not '',
     valid UTF-8, no NUL, no C0/DEL byte,
     no C1, bidi, Tags, noncharacter,
     private-use, zero-width, separator,
     replacement, invisible-operator or
     deprecated-format code point, ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(65532),'x'||char(65532));"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab'||char(65532),char(65532)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire'||char(65532),"
    "'done'||char(65532));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'x'||char(65532)||char(65532));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_object_replacement_text_guard_check(bad, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_object_replacement_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/status (notnull/
     default), a blob holding EF BF BC (db-48),
     empty body (db-49), invalid/truncated UTF-8
     EF BF (db-50), a NUL body (db-51), an ESC
     body (db-52), a CSI body (db-61), an RLO
     and a bidi-isolate body (db-62), a
     tag-letter body (db-63), a noncharacter
     body U+FDD0 (db-64), a private-use body
     U+E000 (db-65), a zero-width/word-joiner
     body (db-66), a separator body U+2028
     (db-67), a replacement body U+FFFD
     (db-69) and an invisible-operator
     body U+2061 (db-71) are not this
     guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-73','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'efbfbc',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0),(1,1,char(0),NULL,0),"
    "(1,1,char(27)||'[31m',NULL,0),(1,1,char(155),NULL,0),"
    "(1,1,char(8238)||char(8294),NULL,0),"
    "(1,1,char(917569),NULL,0),"
    "(1,1,CAST(x'efbf' AS TEXT),NULL,0),"
    "(1,1,char(64976)||char(57344)||char(8203)||char(8288)"
    "||char(8232)||char(65533)||char(8289)||char(8298),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_object_replacement_text_guard_check(iso, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_object_replacement_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_object_replacement_text_guard_check(odd, &g)
        == TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_OBJECT_REPLACEMENT_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_OBJECT_REPLACEMENT_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_OBJECT_REPLACEMENT_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-object-replacement-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-object-replacement-text-guard-ok\n");
  return 0;
}
