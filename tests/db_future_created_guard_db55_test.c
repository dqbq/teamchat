/* db future-created guard test
   (db-55): no present TEXT created
   stamp in the stored shape may
   lead the audit clock. db.c
   stamps created only by the
   CURRENT_TIMESTAMP default, so a
   future stamp is foreign even
   when calendar-real (db-53
   clean), stored as text (db-48),
   non-empty (db-49), valid UTF-8
   (db-50), NUL-free (db-51) and
   control-free (db-52). */
#include <stdio.h>
#include <string.h>
#include "../src/db/future_created_guard_db55.h"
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
int main(void) {
  tc_db_future_created_guard g;
  CHECK(tc_db_future_created_guard_check(NULL, &g)
        == TC_DB_FUTURE_CREATED_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_future_created_guard_check(empty, NULL)
        == TC_DB_FUTURE_CREATED_GUARD_EINVAL);
  CHECK(tc_db_future_created_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never
     clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_future_created_guard_check(empty, &g)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_FUTURE_CREATED_MISSING);
  CHECK(g.rooms == TC_DB_FUTURE_CREATED_MISSING);
  CHECK(g.tasks == TC_DB_FUTURE_CREATED_MISSING);
  CHECK(g.messages == TC_DB_FUTURE_CREATED_MISSING);
  CHECK(tc_db_future_created_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Default stamps (the audit
     second itself) and a past
     stamp stay CLEAN; a second
     audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-55','engineer');"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'past','2000-01-01 00:00:00');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'now');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_future_created_guard_check(good, &g)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(g.rooms == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(g.tasks == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(g.messages == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(tc_db_future_created_guard_problems(&g) == 0);
  tc_db_future_created_guard g2;
  CHECK(tc_db_future_created_guard_check(good, &g2)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* A future stamp in any one
     table flips only that table:
     far-future calendar-real, and
     one day ahead of the clock. */
  const char *future_sql[] = {
    "INSERT INTO agents(name,role,created) VALUES"
    "('x','r','9999-12-31 23:59:59');",
    "INSERT INTO rooms(name,topic,created) VALUES"
    "('x','t',datetime('now','+1 day'));",
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'x','9999-01-01 00:00:00');",
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x',datetime('now','+1 hour'));"
  };
  for (size_t i = 0;
       i < sizeof future_sql / sizeof future_sql[0];
       i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    CHECK(sqlite3_exec(bad, future_sql[i],
                       NULL, NULL, NULL)
          == SQLITE_OK);
    CHECK(tc_db_future_created_guard_check(bad, &g)
          == TC_DB_FUTURE_CREATED_GUARD_OK);
    int verdicts[4] = { g.agents, g.rooms,
                        g.tasks, g.messages };
    for (size_t j = 0; j < 4; j++)
      CHECK(verdicts[j] == (j == i
          ? TC_DB_FUTURE_CREATED_WRONG
          : TC_DB_FUTURE_CREATED_CLEAN));
    CHECK(tc_db_future_created_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: malformed
     future-looking text (db-53),
     NULL created (notnull/default)
     and blob created (db-48) are
     not this guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created) VALUES"
    "('a','r','9999/12/31 23:59:59'),"
    "('b','r',NULL),('c','r',x'32303236');"
    "INSERT INTO rooms(name,topic,created) VALUES"
    "('r','t','not-a-time');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_future_created_guard_check(iso, &g)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(g.rooms == TC_DB_FUTURE_CREATED_CLEAN);
  CHECK(tc_db_future_created_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no created
     column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW messages AS SELECT 1 AS id,"
    "'2000-01-01 00:00:00' AS created;");
  CHECK(odd != NULL);
  CHECK(tc_db_future_created_guard_check(odd, &g)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(g.messages == TC_DB_FUTURE_CREATED_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE agents(id INTEGER);");
  CHECK(nocol != NULL);
  CHECK(tc_db_future_created_guard_check(nocol, &g)
        == TC_DB_FUTURE_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_FUTURE_CREATED_WRONG);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-future-created-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-future-created-guard-ok\n");
  return 0;
}
