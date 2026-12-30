/* db text-storage guard test
   (db-48): no canonical TEXT column
   may hold a present value stored
   as blob/integer/real. Schema
   guards read declarations, which a
   blob satisfies, and db-47 reads
   id values: stored TEXT values'
   classes are evidence only this
   guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/text_storage_guard_db48.h"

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
  tc_db_text_storage_guard g;
  /* Argument guards. */
  CHECK(tc_db_text_storage_guard_check(NULL, &g)
        == TC_DB_TEXT_STORAGE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_text_storage_guard_check(empty, NULL)
        == TC_DB_TEXT_STORAGE_GUARD_EINVAL);
  CHECK(tc_db_text_storage_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_text_storage_guard_check(empty, &g)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(g.agents == TC_DB_TEXT_STORAGE_MISSING
        && g.rooms == TC_DB_TEXT_STORAGE_MISSING
        && g.tasks == TC_DB_TEXT_STORAGE_MISSING
        && g.messages
            == TC_DB_TEXT_STORAGE_MISSING);
  CHECK(tc_db_text_storage_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical schema with the rows
     db.c writes: all CLEAN, and a
     second audit agrees (read-only).
     A numeric literal bound into a
     TEXT column is converted by
     affinity and stored as text, so
     it stays clean: only a value
     affinity cannot convert, a blob,
     is this guard's fault. */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role)"
    " VALUES('db-48','engineer');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab',42);"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'wire guard');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'hello');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_text_storage_guard_check(good, &g)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(g.agents == TC_DB_TEXT_STORAGE_CLEAN
        && g.rooms == TC_DB_TEXT_STORAGE_CLEAN
        && g.tasks == TC_DB_TEXT_STORAGE_CLEAN
        && g.messages == TC_DB_TEXT_STORAGE_CLEAN);
  CHECK(tc_db_text_storage_guard_problems(&g) == 0);
  tc_db_text_storage_guard g2;
  CHECK(tc_db_text_storage_guard_check(good, &g2)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Blob rows the other guards pass:
     a blob agent name, room topic,
     task status and message body are
     not NULL, compare distinct, and
     leave ids and references exact,
     so declaration, FK and orphan
     facets stay clean. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role)"
    " VALUES(x'fffe','foreign');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('blob-room',x'00ff');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status) VALUES(1,1,'blob task',x'ff');"
    "INSERT INTO messages(room_id,agent_id,"
    "body) VALUES(1,1,x'feff');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_text_storage_guard_check(bad, &g)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(g.agents == TC_DB_TEXT_STORAGE_WRONG
        && g.rooms == TC_DB_TEXT_STORAGE_WRONG
        && g.tasks == TC_DB_TEXT_STORAGE_WRONG
        && g.messages == TC_DB_TEXT_STORAGE_WRONG);
  CHECK(tc_db_text_storage_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/
     status is an absence for the
     notnull/default verdicts, and a
     non-integer reply_to is the reply
     audits' verdict, not this one's,
     while TEXT values stay text. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-48','engineer',NULL);"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,"
    "body,created,reply_to)"
    " VALUES(1,1,'hi',NULL,'later');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_text_storage_guard_check(iso, &g)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(g.agents == TC_DB_TEXT_STORAGE_CLEAN
        && g.rooms == TC_DB_TEXT_STORAGE_CLEAN
        && g.tasks == TC_DB_TEXT_STORAGE_CLEAN
        && g.messages == TC_DB_TEXT_STORAGE_CLEAN);
  CHECK(tc_db_text_storage_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table with no TEXT columns cannot
     be proven text-clean: WRONG,
     never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"
    " 'x' AS name, 'y' AS role,"
    " 'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_text_storage_guard_check(odd, &g)
        == TC_DB_TEXT_STORAGE_GUARD_OK);
  CHECK(g.agents == TC_DB_TEXT_STORAGE_WRONG);
  CHECK(g.rooms == TC_DB_TEXT_STORAGE_WRONG);
  CHECK(g.tasks == TC_DB_TEXT_STORAGE_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-text-storage-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-text-storage-guard-ok\n");
  return 0;
}
