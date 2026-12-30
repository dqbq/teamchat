/* db private-use-text guard test
   (db-65): no present TEXT value in
   agents/rooms/tasks/messages may
   hold a Unicode private-use code
   point -- U+E000..U+F8FF,
   U+F0000..U+FFFFD or
   U+100000..U+10FFFD. Earlier
   facets pass one: 'alice'||
   char(57344) (U+E000) is stored
   as text (db-48), is not ''
   (db-49), is valid UTF-8
   (db-50), holds no NUL (db-51),
   no C0/DEL byte (db-52), no C1
   control (db-61), no bidi control
   (db-62), no Tags character
   (db-63) and no noncharacter
   (db-64); only this scan names
   the code point with no standard
   meaning any reader can render. */
#include <stdio.h>
#include <string.h>
#include "../src/db/private_use_text_guard_db65.h"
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
#define ALL(g, v) ((g).agents == TC_DB_PRIVATE_USE_TEXT_##v \
  && (g).rooms == TC_DB_PRIVATE_USE_TEXT_##v \
  && (g).tasks == TC_DB_PRIVATE_USE_TEXT_##v \
  && (g).messages == TC_DB_PRIVATE_USE_TEXT_##v)
int main(void) {
  tc_db_private_use_text_guard g;
  CHECK(tc_db_private_use_text_guard_check(NULL, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_private_use_text_guard_check(empty, NULL)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_EINVAL);
  CHECK(tc_db_private_use_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_private_use_text_guard_check(empty, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_private_use_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: all CLEAN, second audit agrees
     (read-only). Neighbours stay clean: U+D7FF
     just below U+E000, U+F900 just past U+F8FF,
     U+FDCF, U+FFFD replacement, tag U+E0001,
     variation selector U+E0100, unassigned
     U+EFFFF just below U+F0000, noncharacters
     U+FFFFE and U+10FFFE just past the
     supplementary ranges (db-64), an emoji,
     Bangla text, an empty status (db-49) and a
     NULL reply_to opener (db-13 legacy). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-65',"
    "'a'||char(55295)||'b'||char(63744)||char(64975)"
    "||char(917761)||char(917760));"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "'upgrade'||char(65533)||char(983039));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire private use guard','');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'a'||char(1048574)||'b'||char(1114110)"
    "||char(128512)"
    "||CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT),NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_private_use_text_guard_check(good, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_private_use_text_guard_problems(&g) == 0);
  tc_db_private_use_text_guard g2;
  CHECK(tc_db_private_use_text_guard_check(good, &g2)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Private-use rows other guards pass: all six
     range boundaries -- U+E000 agent name,
     U+F8FF agent role, U+F0000 room name,
     U+FFFFD room topic, U+100000 task text and
     U+10FFFD task status, plus a mid-range
     U+E123 message body -- not NULL, distinct,
     stored as text, not '', valid UTF-8, no
     NUL, no C0/DEL byte, no C1, bidi, Tags or
     noncharacter code point, ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(57344),'x'||char(63743));"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab'||char(983040),char(1048573)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire'||char(1048576),"
    "'done'||char(1114109));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'x'||char(57635));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_private_use_text_guard_check(bad, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_private_use_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/status (notnull/
     default), a blob holding EE 80 80 (db-48),
     empty body (db-49), invalid/truncated UTF-8,
     a surrogate encoding ED A0 80 and a
     past-maximum F4 90 80 80 (db-50), a NUL body
     (db-51), an ESC body (db-52), a CSI body
     (db-61), an RLO body (db-62), a tag-letter
     body (db-63) and noncharacter bodies
     U+FDD0/U+FFFE/U+10FFFF (db-64) are not this
     guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-65','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'ee8080',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0),(1,1,char(0),NULL,0),"
    "(1,1,char(27)||'[31m',NULL,0),(1,1,char(155),NULL,0),"
    "(1,1,char(8238),NULL,0),(1,1,char(917569),NULL,0),"
    "(1,1,CAST(x'ee80' AS TEXT),NULL,0),"
    "(1,1,CAST(x'eda080' AS TEXT),NULL,0),"
    "(1,1,CAST(x'f4908080' AS TEXT),NULL,0),"
    "(1,1,char(64976)||char(65534)||char(1114111),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_private_use_text_guard_check(iso, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_private_use_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_private_use_text_guard_check(odd, &g)
        == TC_DB_PRIVATE_USE_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_PRIVATE_USE_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_PRIVATE_USE_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_PRIVATE_USE_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-private-use-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-private-use-text-guard-ok\n");
  return 0;
}
