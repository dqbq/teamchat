/* db empty-payload guard test
   (db-49): no agents.name,
   rooms.name, tasks.task or
   messages.body may be ''. Every
   declaration guard is satisfied
   by '' (not NULL, distinct,
   stored as text), so an empty
   payload is evidence only this
   guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/empty_payload_guard_db49.h"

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
  tc_db_empty_payload_guard g;
  /* Argument guards. */
  CHECK(tc_db_empty_payload_guard_check(NULL, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_empty_payload_guard_check(empty, NULL)
        == TC_DB_EMPTY_PAYLOAD_GUARD_EINVAL);
  CHECK(tc_db_empty_payload_guard_problems(NULL)
        == -1);
  /* No tables at all: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_empty_payload_guard_check(empty, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(g.agents == TC_DB_EMPTY_PAYLOAD_MISSING
        && g.rooms == TC_DB_EMPTY_PAYLOAD_MISSING
        && g.tasks == TC_DB_EMPTY_PAYLOAD_MISSING
        && g.messages
            == TC_DB_EMPTY_PAYLOAD_MISSING);
  CHECK(tc_db_empty_payload_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical schema with the rows
     db.c writes: all CLEAN, and a
     second audit agrees (read-only).
     Empty role/topic are legitimate
     (the facade stores '' for NULL)
     and a whitespace-only payload
     is not empty (bad_name accepts
     it), so both stay clean: only
     exactly '' is this guard's
     fault. */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role)"
    " VALUES('db-49','');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status) VALUES(1,1,'wire guard','');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,' ');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_empty_payload_guard_check(good, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(g.agents == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.rooms == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.tasks == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.messages == TC_DB_EMPTY_PAYLOAD_CLEAN);
  CHECK(tc_db_empty_payload_guard_problems(&g) == 0);
  tc_db_empty_payload_guard g2;
  CHECK(tc_db_empty_payload_guard_check(good, &g2)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Empty rows the other guards
     pass: an empty agent name, room
     name, task and message body are
     not NULL, compare distinct, are
     stored as text, and leave ids
     and references exact, so
     declaration, FK and orphan
     facets stay clean. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role)"
    " VALUES('','foreign');"
    "INSERT INTO rooms(name,topic)"
    " VALUES('','empty room');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'');"
    "INSERT INTO messages(room_id,agent_id,"
    "body) VALUES(1,1,'');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_empty_payload_guard_check(bad, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(g.agents == TC_DB_EMPTY_PAYLOAD_WRONG
        && g.rooms == TC_DB_EMPTY_PAYLOAD_WRONG
        && g.tasks == TC_DB_EMPTY_PAYLOAD_WRONG
        && g.messages == TC_DB_EMPTY_PAYLOAD_WRONG);
  CHECK(tc_db_empty_payload_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Facet isolation: NULL created/
     status is an absence for the
     notnull/default verdicts, an
     empty blob body is db-48's
     storage-class verdict (x''=''
     is false), and a non-integer
     reply_to is the reply audits'
     verdict, not this one's. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-49','engineer',NULL);"
    "INSERT INTO rooms(name,topic)"
    " VALUES('lab','upgrade');"
    "INSERT INTO tasks(room_id,agent_id,task,"
    "status,created)"
    " VALUES(1,1,'iso',NULL,NULL);"
    "INSERT INTO messages(room_id,agent_id,"
    "body,created,reply_to)"
    " VALUES(1,1,x'',NULL,'later');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_empty_payload_guard_check(iso, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(g.agents == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.rooms == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.tasks == TC_DB_EMPTY_PAYLOAD_CLEAN
        && g.messages == TC_DB_EMPTY_PAYLOAD_CLEAN);
  CHECK(tc_db_empty_payload_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* A view in place of a table and a
     table with no payload column
     cannot be proven non-empty:
     WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,"
    " 'x' AS name, 'y' AS role,"
    " 'z' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_empty_payload_guard_check(odd, &g)
        == TC_DB_EMPTY_PAYLOAD_GUARD_OK);
  CHECK(g.agents == TC_DB_EMPTY_PAYLOAD_WRONG);
  CHECK(g.rooms == TC_DB_EMPTY_PAYLOAD_WRONG);
  CHECK(g.tasks == TC_DB_EMPTY_PAYLOAD_MISSING);
  sqlite3_close(odd);

  if (fails) {
    printf("db-empty-payload-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-empty-payload-guard-ok\n");
  return 0;
}
