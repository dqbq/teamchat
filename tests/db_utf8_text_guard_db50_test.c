/* db utf8-text guard test
   (db-50): no present TEXT value
   in agents/rooms/tasks/messages
   may hold invalid UTF-8. typeof
   still reports 'text' for
   CAST(x'ff' AS TEXT), so db-48
   and every declaration guard
   pass it; only reading the
   bytes names it. */
#include <stdio.h>
#include <string.h>
#include "../src/db/utf8_text_guard_db50.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_mem(const char *schema) {
  sqlite3 *db = NULL;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK)
    return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err)
        != SQLITE_OK) {
    printf("schema error: %s\n",
           err ? err : "(none)");
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

static const char *CANONICAL =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER"
  " REFERENCES rooms(id),agent_id INTEGER"
  " REFERENCES agents(id),"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "task TEXT NOT NULL,"
  "status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_utf8_text_guard g;
  /* Argument guards. */
  CHECK(tc_db_utf8_text_guard_check(NULL, &g)
        == TC_DB_UTF8_TEXT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_utf8_text_guard_check(empty, NULL)
        == TC_DB_UTF8_TEXT_GUARD_EINVAL);
  CHECK(tc_db_utf8_text_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_utf8_text_guard_check(empty, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_MISSING
        && g.rooms == TC_DB_UTF8_TEXT_MISSING
        && g.tasks == TC_DB_UTF8_TEXT_MISSING
        && g.messages
            == TC_DB_UTF8_TEXT_MISSING);
  CHECK(tc_db_utf8_text_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical schema with the rows
     db.c writes: all CLEAN, and a
     second audit agrees (read-only).
     Valid two-, three- and
     four-byte sequences and the
     RFC 3629 boundary code points
     U+0800, U+D7FF, U+E000 and
     U+10FFFF stay clean, as do an
     empty role/topic ('' is valid
     UTF-8; its emptiness is
     db-49's verdict). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES("
    "'db-50','caf'||CAST(x'c3a9' AS TEXT));"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab',CAST(x'e0a6b9e0a6bee0a6b2e0a6be'"
    " AS TEXT));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status) VALUES(1,1,"
    "CAST(x'e0a080ed9fbf' AS TEXT),'');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,CAST(x'ee8080f48fbfbf'"
    " AS TEXT));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_utf8_text_guard_check(good, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_CLEAN
        && g.rooms == TC_DB_UTF8_TEXT_CLEAN
        && g.tasks == TC_DB_UTF8_TEXT_CLEAN
        && g.messages == TC_DB_UTF8_TEXT_CLEAN);
  CHECK(tc_db_utf8_text_guard_problems(&g) == 0);
  tc_db_utf8_text_guard g2;
  CHECK(tc_db_utf8_text_guard_check(good, &g2)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Invalid rows the other guards
     pass: a 0xFF agent name, a
     surrogate room topic, an
     overlong task status and a
     past-U+10FFFF message body are
     not NULL, compare distinct,
     are stored as text, are not
     '', and leave ids and
     references exact, so
     declaration, db-48, db-49, FK
     and orphan facets stay clean. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role) VALUES("
    "CAST(x'ff' AS TEXT),'foreign');"
    "INSERT INTO rooms(name,topic) VALUES("
    "'lab',CAST(x'eda080' AS TEXT));"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status) VALUES(1,1,'wire',"
    "CAST(x'c0af' AS TEXT));"
    "INSERT INTO messages(room_id,agent_id,"
    "body) VALUES(1,1,"
    "CAST(x'f4908080' AS TEXT));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_utf8_text_guard_check(bad, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_WRONG
        && g.rooms == TC_DB_UTF8_TEXT_WRONG
        && g.tasks == TC_DB_UTF8_TEXT_WRONG
        && g.messages == TC_DB_UTF8_TEXT_WRONG);
  CHECK(tc_db_utf8_text_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Every invalid shape in one
     table: stray continuation,
     truncated two- and three-byte
     sequences, overlong three- and
     four-byte forms, C1, F5, the
     U+DFFF surrogate, and a valid
     prefix hiding a bad tail. The
     other tables stay clean. */
  sqlite3 *shapes = open_mem(CANONICAL);
  CHECK(shapes != NULL);
  CHECK(sqlite3_exec(shapes,
    "INSERT INTO agents(name,role)"
    " VALUES('db-50','engineer');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'shapes');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,CAST(x'80' AS TEXT)),"
    "(1,1,CAST(x'c3' AS TEXT)),"
    "(1,1,CAST(x'e282' AS TEXT)),"
    "(1,1,CAST(x'e080af' AS TEXT)),"
    "(1,1,CAST(x'f08080af' AS TEXT)),"
    "(1,1,CAST(x'c1bf' AS TEXT)),"
    "(1,1,CAST(x'f5808080' AS TEXT)),"
    "(1,1,CAST(x'edbfbf' AS TEXT)),"
    "(1,1,'ok'||CAST(x'ff' AS TEXT));",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_utf8_text_guard_check(shapes, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_CLEAN
        && g.rooms == TC_DB_UTF8_TEXT_CLEAN
        && g.tasks == TC_DB_UTF8_TEXT_CLEAN
        && g.messages == TC_DB_UTF8_TEXT_WRONG);
  CHECK(tc_db_utf8_text_guard_problems(&g) == 1);
  sqlite3_close(shapes);
  /* Facet isolation: NULL created/
     status is an absence for the
     notnull/default verdicts, a
     blob body is db-48's
     storage-class verdict, and an
     empty body is db-49's verdict,
     not this one's. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-50','engineer',NULL);"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,"
    "body,created,reply_to)"
    " VALUES(1,1,x'ff',NULL,0),"
    "(1,1,'',NULL,0);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_utf8_text_guard_check(iso, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_CLEAN
        && g.rooms == TC_DB_UTF8_TEXT_CLEAN
        && g.tasks == TC_DB_UTF8_TEXT_CLEAN
        && g.messages == TC_DB_UTF8_TEXT_CLEAN);
  CHECK(tc_db_utf8_text_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table with no TEXT column
     cannot be proven valid: WRONG,
     never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"
    " 'x' AS name, 'y' AS role,"
    " 'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_utf8_text_guard_check(odd, &g)
        == TC_DB_UTF8_TEXT_GUARD_OK);
  CHECK(g.agents == TC_DB_UTF8_TEXT_WRONG);
  CHECK(g.rooms == TC_DB_UTF8_TEXT_WRONG);
  CHECK(g.tasks == TC_DB_UTF8_TEXT_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-utf8-text-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-utf8-text-guard-ok\n");
  return 0;
}
