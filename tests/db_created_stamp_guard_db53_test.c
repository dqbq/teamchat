/* db created-stamp guard test (db-53): every
   present TEXT created value in agents/rooms/
   tasks/messages must be a calendar-real
   "YYYY-MM-DD HH:MM:SS" stamp, the only shape
   CURRENT_TIMESTAMP stores and message_time
   accepts. '2026-02-29 12:00:00' is stored as
   text (db-48), is not '' (db-49), is valid
   UTF-8 (db-50), holds no NUL (db-51) and no
   control (db-52), so only a stamp scan names
   it; readers reject the row for its time. */
#include <stdio.h>
#include <string.h>
#include "../src/db/created_stamp_guard_db53.h"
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
#define ALL(g, v) ((g).agents == TC_DB_CREATED_STAMP_##v \
  && (g).rooms == TC_DB_CREATED_STAMP_##v \
  && (g).tasks == TC_DB_CREATED_STAMP_##v \
  && (g).messages == TC_DB_CREATED_STAMP_##v)
int main(void) {
  tc_db_created_stamp_guard g;
  CHECK(tc_db_created_stamp_guard_check(NULL, &g)
        == TC_DB_CREATED_STAMP_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_created_stamp_guard_check(empty, NULL)
        == TC_DB_CREATED_STAMP_GUARD_EINVAL);
  CHECK(tc_db_created_stamp_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_created_stamp_guard_check(empty, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(ALL(g, MISSING));
  CHECK(tc_db_created_stamp_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Canonical rows: default stamps plus explicit
     leap days (2024 and 2000), month ends and
     23:59:59 stay CLEAN; second audit agrees
     (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-53','engineer','2024-02-29 23:59:59');"
    "INSERT INTO rooms(name,topic,created)"
    " VALUES('lab','upgrade','2000-02-29 00:00:00');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'wire stamp guard','2026-04-30 12:00:00');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'hello');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_stamp_guard_check(good, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_created_stamp_guard_problems(&g) == 0);
  tc_db_created_stamp_guard g2;
  CHECK(tc_db_created_stamp_guard_check(good, &g2)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Stamp rows other guards pass: impossible
     leap day, free text, ISO T/Z form and
     hour 24 -- not NULL, distinct, stored as
     text, not '', valid UTF-8, no NUL/control,
     ids exact. */
  sqlite3 *bad = open_mem(CANONICAL);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "INSERT INTO agents(name,role,created)"
    " VALUES('alice','foreign','2026-02-29 12:00:00');"
    "INSERT INTO rooms(name,topic,created)"
    " VALUES('lab','upgrade','not-a-time');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'wire','2026-01-01T00:00:00Z');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','2026-01-01 24:00:00');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_stamp_guard_check(bad, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_created_stamp_guard_problems(&g) == 4);
  sqlite3_close(bad);
  /* Boundary stamps: 1900-02-29 (century, not
     leap), month 13, day 00, minute 60, second
     60, year 0000, truncated and trailing-junk
     forms are refused, while 2026-12-31
     23:59:59 stays clean. */
  sqlite3 *edge = open_mem(CANONICAL);
  CHECK(edge != NULL);
  CHECK(sqlite3_exec(edge,
    "INSERT INTO agents(name,role,created) VALUES"
    "('a1','e','2026-12-31 23:59:59'),"
    "('a2','e','1900-02-29 00:00:00');"
    "INSERT INTO rooms(name,topic,created) VALUES"
    "('r1','t','2026-13-01 00:00:00'),"
    "('r2','t','2026-01-00 00:00:00');"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'t','2026-01-01 00:60:00'),"
    "(1,1,'t','2026-01-01 00:00:60');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','0000-01-01 00:00:00'),"
    "(1,1,'x','2026-01-01 00:00'),"
    "(1,1,'x','2026-01-01 00:00:00 ');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_stamp_guard_check(edge, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(ALL(g, WRONG));
  CHECK(tc_db_created_stamp_guard_problems(&g) == 4);
  sqlite3_close(edge);
  /* Facet isolation: NULL created (notnull/
     default) and blob created (db-48; TEXT
     affinity turns a bare integer into text
     '20260101', which is a stamp verdict, so
     only a blob proves the non-text skip)
     are not this guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created)"
    " VALUES('db-53','engineer',NULL);"
    "INSERT INTO rooms(name,topic,created)"
    " VALUES('lab','upgrade',x'3230323630313031');"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'iso',x'32303236');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x',NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_stamp_guard_check(iso, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(ALL(g, CLEAN));
  CHECK(tc_db_created_stamp_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no created column: WRONG,
     never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW agents AS SELECT 1 AS id,'x' AS name,"
    "'y' AS role,'2026-01-01 00:00:00' AS created;"
    "CREATE TABLE rooms(id INTEGER);");
  CHECK(odd != NULL);
  CHECK(tc_db_created_stamp_guard_check(odd, &g)
        == TC_DB_CREATED_STAMP_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_STAMP_WRONG);
  CHECK(g.rooms == TC_DB_CREATED_STAMP_WRONG);
  CHECK(g.tasks == TC_DB_CREATED_STAMP_MISSING);
  sqlite3_close(odd);
  if (fails) {
    printf("db-created-stamp-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-created-stamp-guard-ok\n");
  return 0;
}
