/* db zero-width-text guard test
   (db-66): no present TEXT value in
   agents/rooms/tasks/messages may
   hold a zero-width format
   character -- U+200B, U+2060 or
   U+FEFF. Earlier facets pass
   one: 'alice'||char(8203)
   (U+200B) is stored as text
   (db-48), is not '' (db-49), is
   valid UTF-8 (db-50), holds no
   NUL (db-51), no C0/DEL byte
   (db-52), no C1 control (db-61),
   no bidi control (db-62), no
   Tags character (db-63), no
   noncharacter (db-64) and no
   private-use code point (db-65);
   only this scan names the
   character no reader can see. */
#include <stdio.h>
#include <string.h>
#include "../src/db/zero_width_text_guard_db66.h"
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
#define ALL(g, v) ((g).agents == TC_DB_ZERO_WIDTH_TEXT_##v \
  && (g).rooms == TC_DB_ZERO_WIDTH_TEXT_##v \
  && (g).tasks == TC_DB_ZERO_WIDTH_TEXT_##v \
  && (g).messages == TC_DB_ZERO_WIDTH_TEXT_##v)
int main(void) {
  tc_db_zero_width_text_guard g;
  CHECK(tc_db_zero_width_text_guard_check(NULL, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_zero_width_text_guard_check(empty, NULL)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_EINVAL);
  CHECK(tc_db_zero_width_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_zero_width_text_guard_check(empty, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_zero_width_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: all CLEAN, second audit agrees
     (read-only). Neighbours stay clean: U+200A
     hair space just below U+200B, U+200C ZWNJ,
     U+200D ZWJ, U+200E/U+200F marks (db-62),
     U+2061 invisible operator just past U+2060,
     U+FE0F variation selector, U+FF00 fullwidth
     just past U+FEFF, U+00A0 no-break space, an
     emoji, Bangla text, an empty status (db-49)
     and a NULL reply_to opener (db-13 legacy). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-66',"
    "'a'||char(8202)||'b'||char(8204)||char(8205)"
    "||char(8206)||char(8207));"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "'upgrade'||char(8289)||char(65039));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire zero width guard','');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'a'||char(65280)||'b'||char(160)"
    "||char(128512)"
    "||CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT),NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_zero_width_text_guard_check(good, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_zero_width_text_guard_problems(&g) == 0);
  tc_db_zero_width_text_guard g2;
  CHECK(tc_db_zero_width_text_guard_check(good, &g2)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Zero-width rows other guards pass: all three
     code points across the tables -- U+200B agent
     name, U+2060 agent role, U+FEFF room name,
     U+200B room topic, U+2060 task text and
     U+FEFF task status, plus all three in a
     message body -- not NULL, distinct, stored
     as text, not '', valid UTF-8, no NUL, no
     C0/DEL byte, no C1, bidi, Tags, noncharacter
     or private-use code point, ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(8203),'x'||char(8288));"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab'||char(65279),char(8203)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire'||char(8288),"
    "'done'||char(65279));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'x'||char(8203)||char(8288)"
    "||char(65279));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_zero_width_text_guard_check(bad, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_zero_width_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/status (notnull/
     default), a blob holding E2 80 8B (db-48),
     empty body (db-49), invalid/truncated UTF-8
     E2 80 and EF BB (db-50), a NUL body (db-51),
     an ESC body (db-52), a CSI body (db-61), an
     RLO body (db-62), a tag-letter body (db-63),
     a noncharacter body U+FDD0 (db-64) and a
     private-use body U+E000 (db-65) are not this
     guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-66','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'e2808b',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0),(1,1,char(0),NULL,0),"
    "(1,1,char(27)||'[31m',NULL,0),(1,1,char(155),NULL,0),"
    "(1,1,char(8238),NULL,0),(1,1,char(917569),NULL,0),"
    "(1,1,CAST(x'e280' AS TEXT),NULL,0),"
    "(1,1,CAST(x'efbb' AS TEXT),NULL,0),"
    "(1,1,char(64976)||char(57344),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_zero_width_text_guard_check(iso, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_zero_width_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_zero_width_text_guard_check(odd, &g)
        == TC_DB_ZERO_WIDTH_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_ZERO_WIDTH_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_ZERO_WIDTH_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_ZERO_WIDTH_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-zero-width-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-zero-width-text-guard-ok\n");
  return 0;
}
