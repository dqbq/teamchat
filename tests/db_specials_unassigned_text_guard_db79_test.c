/* db specials-unassigned-text
   guard test (db-79): no present
   TEXT value in agents/rooms/
   tasks/messages may hold an
   unassigned Specials code point
   U+FFF0-U+FFF8. Earlier facets
   pass one: 'alice'||char(65520)
   is stored as text (db-48), is
   not '' (db-49), is valid UTF-8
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
   (db-71), no deprecated format
   character (db-72), no object
   replacement (db-73), no soft
   hyphen (db-74), no grapheme
   joiner (db-75); only this scan
   names it; held db-68/db-70 not duplicated. */
#include <stdio.h>
#include <string.h>
#include "../src/db/specials_unassigned_text_guard_db79.h"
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
#define ALL(g, v) ((g).agents == TC_DB_SPECIALS_UNASSIGNED_TEXT_##v \
  && (g).rooms == TC_DB_SPECIALS_UNASSIGNED_TEXT_##v \
  && (g).tasks == TC_DB_SPECIALS_UNASSIGNED_TEXT_##v \
  && (g).messages == TC_DB_SPECIALS_UNASSIGNED_TEXT_##v)
int main(void) {
  tc_db_specials_unassigned_text_guard g;
  CHECK(tc_db_specials_unassigned_text_guard_check(NULL, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_specials_unassigned_text_guard_check(empty, NULL)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_EINVAL);
  CHECK(tc_db_specials_unassigned_text_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_specials_unassigned_text_guard_check(empty, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_specials_unassigned_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: all CLEAN, second audit agrees
     (read-only). Neighbours stay clean: U+FFEE
     halfwidth white circle below the range,
     U+00A0 no-break space, an emoji, Bangla
     text, an empty status (db-49) and a NULL
     reply_to opener (db-13 legacy). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-79',"
    "'a'||char(65518)||'b');"
    "INSERT INTO rooms(name,topic) VALUES('lab',"
    "'upgrade'||char(160));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire specials unassigned guard','');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'a'||char(128512)"
    "||CAST(x'e0a6b9e0a6bee0a6b2e0a6be' AS TEXT),NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_specials_unassigned_text_guard_check(good, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_specials_unassigned_text_guard_problems(&g) == 0);
  tc_db_specials_unassigned_text_guard g2;
  CHECK(tc_db_specials_unassigned_text_guard_check(good, &g2)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Unassigned-Specials rows other guards
     pass: U+FFF0/U+FFF4/U+FFF8 across the
     tables -- agent name, agent role, room
     name, room topic, task text and task
     status, plus twice in a message body --
     not NULL, distinct, stored as text, not
     '', valid UTF-8, no NUL, no C0/DEL byte,
     no C1, bidi, Tags, noncharacter,
     private-use, zero-width, separator,
     replacement, invisible-operator,
     deprecated-format, object-replacement,
     soft-hyphen or grapheme-joiner code
     point, ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "'alice'||char(65520),'x'||char(65528));"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab'||char(65524),char(65521)||'topic');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'wire'||char(65522),"
    "'done'||char(65527));"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'x'||char(65523)||char(65526));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_specials_unassigned_text_guard_check(bad, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_specials_unassigned_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/status (notnull/
     default), a blob holding EF BF B0 (db-48),
     empty body (db-49), invalid/truncated UTF-8
     EF BF (db-50), a NUL body (db-51), an ESC
     body (db-52), a CSI body (db-61), an RLO
     and a bidi-isolate body (db-62), a
     tag-letter body (db-63), a noncharacter
     body U+FDD0 (db-64), a private-use body
     U+E000 (db-65), a zero-width/word-joiner
     body (db-66), a separator body U+2028
     (db-67), a held annotation body U+FFF9
     (db-68), a replacement body U+FFFD
     (db-69), an invisible-operator body
     U+2061 (db-71), a deprecated-format body
     U+206A (db-72), an object-replacement
     body U+FFFC (db-73), a soft-hyphen body
     U+00AD (db-74) and a grapheme-joiner
     body U+034F (db-75) are not this
     verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-79','engineer',NULL);"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,body,created,reply_to)"
    " VALUES(1,1,x'efbfb0',NULL,0),(1,1,'',NULL,0),"
    "(1,1,CAST(x'ff' AS TEXT),NULL,0),(1,1,char(0),NULL,0),"
    "(1,1,char(27)||'[31m',NULL,0),(1,1,char(155),NULL,0),"
    "(1,1,char(8238)||char(8294),NULL,0),"
    "(1,1,char(917569),NULL,0),"
    "(1,1,CAST(x'efbf' AS TEXT),NULL,0),"
    "(1,1,char(64976)||char(57344)||char(8203)||char(8288)"
    "||char(8232)||char(65529)||char(65533)||char(8289)"
    "||char(8298)||char(65532)||char(173)||char(847),NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_specials_unassigned_text_guard_check(iso, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_specials_unassigned_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no TEXT column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_specials_unassigned_text_guard_check(odd, &g)
        == TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_SPECIALS_UNASSIGNED_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_SPECIALS_UNASSIGNED_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_SPECIALS_UNASSIGNED_TEXT_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-specials-unassigned-text-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-specials-unassigned-text-guard-ok\n");
  return 0;
}
