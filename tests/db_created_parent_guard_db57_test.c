/* db created-parent guard test (db-57): no present
   TEXT child created stamp in the stored shape may
   precede its room/agent parent's stamp. db.c stamps
   created only by CURRENT_TIMESTAMP and a task or
   message is stored only once both parents exist, so
   a child older than its parent is foreign even when
   calendar-real (db-53), text (db-48), non-empty
   (db-49), valid UTF-8 (db-50), NUL-free (db-51),
   control-free (db-52), not future (db-55) and
   non-decreasing in its own table (db-56). */
#include <stdio.h>
#include <string.h>
#include "../src/db/created_parent_guard_db57.h"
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
  "created TEXT DEFAULT CURRENT_TIMESTAMP,reply_to INTEGER DEFAULT 0);"
  "INSERT INTO agents(name,role,created)"
  " VALUES('a','r','2020-01-01 00:00:00');"
  "INSERT INTO rooms(name,topic,created)"
  " VALUES('lab','t','2020-01-01 00:00:00');";
int main(void) {
  tc_db_created_parent_guard g;
  CHECK(tc_db_created_parent_guard_check(NULL, &g)
        == TC_DB_CREATED_PARENT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_created_parent_guard_check(empty, NULL)
        == TC_DB_CREATED_PARENT_GUARD_EINVAL);
  CHECK(tc_db_created_parent_guard_problems(NULL) == -1);
  /* No child tables: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_created_parent_guard_check(empty, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.tasks_room == TC_DB_CREATED_PARENT_MISSING);
  CHECK(g.tasks_agent == TC_DB_CREATED_PARENT_MISSING);
  CHECK(g.messages_room == TC_DB_CREATED_PARENT_MISSING);
  CHECK(g.messages_agent == TC_DB_CREATED_PARENT_MISSING);
  CHECK(tc_db_created_parent_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Equal (same-second) and later child stamps
     stay CLEAN; a second audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'same','2020-01-01 00:00:00');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'later','2020-01-02 00:00:00');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_parent_guard_check(good, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.tasks_room == TC_DB_CREATED_PARENT_CLEAN);
  CHECK(g.tasks_agent == TC_DB_CREATED_PARENT_CLEAN);
  CHECK(g.messages_room == TC_DB_CREATED_PARENT_CLEAN);
  CHECK(g.messages_agent == TC_DB_CREATED_PARENT_CLEAN);
  CHECK(tc_db_created_parent_guard_problems(&g) == 0);
  tc_db_created_parent_guard g2;
  CHECK(tc_db_created_parent_guard_check(good, &g2)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* A child one second before one parent flips
     only that relation; the other parent is stamped
     earlier still, so it stays CLEAN. */
  const char *back_sql[] = {
    "UPDATE rooms SET created='2020-01-02 00:00:00';"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'x','2020-01-01 23:59:59');",
    "UPDATE agents SET created='2020-01-02 00:00:00';"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'x','2020-01-01 23:59:59');",
    "UPDATE rooms SET created='2020-01-02 00:00:00';"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','2020-01-01 23:59:59');",
    "UPDATE agents SET created='2020-01-02 00:00:00';"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','2020-01-01 23:59:59');"
  };
  for (size_t i = 0;
       i < sizeof back_sql / sizeof back_sql[0];
       i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    CHECK(sqlite3_exec(bad, back_sql[i],
                       NULL, NULL, NULL)
          == SQLITE_OK);
    CHECK(tc_db_created_parent_guard_check(bad, &g)
          == TC_DB_CREATED_PARENT_GUARD_OK);
    int verdicts[4] = { g.tasks_room, g.tasks_agent,
                        g.messages_room,
                        g.messages_agent };
    for (size_t j = 0; j < 4; j++)
      CHECK(verdicts[j] == (j == i
          ? TC_DB_CREATED_PARENT_WRONG
          : TC_DB_CREATED_PARENT_CLEAN));
    CHECK(tc_db_created_parent_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: malformed (db-53), NULL
     (notnull/default) and blob (db-48) created on
     either side and an orphan parent (health/FK)
     are skipped; a real predating child beside
     them still flips. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created) VALUES"
    "('b','r','not-a-time'),('c','r',NULL),"
    "('d','r',x'32303236');"
    "INSERT INTO rooms(name,topic,created)"
    " VALUES('old','t','1999-01-01 00:00:00');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(2,2,'x','2000-01-01 00:00:00'),"
    "(2,3,'x','2000-01-01 00:00:00'),"
    "(2,4,'x','2000-01-01 00:00:00'),"
    "(2,99,'x','2000-01-01 00:00:00'),"
    "(2,1,'x',NULL),(2,1,'x',x'32303030'),"
    "(2,1,'x','not-a-time');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_parent_guard_check(iso, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.messages_agent == TC_DB_CREATED_PARENT_CLEAN);
  CHECK(tc_db_created_parent_guard_problems(&g) == 0);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'old','2019-12-31 23:59:59');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_parent_guard_check(iso, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.messages_room == TC_DB_CREATED_PARENT_WRONG);
  CHECK(g.messages_agent == TC_DB_CREATED_PARENT_WRONG);
  sqlite3_close(iso);
  /* View child / child with no
     created column / missing
     parent table: WRONG, never
     clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW messages AS SELECT 1 AS id,"
    "1 AS room_id,1 AS agent_id,"
    "'2000-01-01 00:00:00' AS created;");
  CHECK(odd != NULL);
  CHECK(tc_db_created_parent_guard_check(odd, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.messages_room == TC_DB_CREATED_PARENT_WRONG);
  CHECK(g.messages_agent == TC_DB_CREATED_PARENT_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE tasks(id INTEGER);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER,agent_id INTEGER,"
    "created TEXT);");
  CHECK(nocol != NULL);
  CHECK(tc_db_created_parent_guard_check(nocol, &g)
        == TC_DB_CREATED_PARENT_GUARD_OK);
  CHECK(g.tasks_room == TC_DB_CREATED_PARENT_WRONG);
  CHECK(g.messages_room == TC_DB_CREATED_PARENT_WRONG);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-created-parent-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-created-parent-guard-ok\n");
  return 0;
}
