/* db null-created guard test (db-58): no row in
   agents/rooms/tasks/messages may store created
   NULL. db.c stamps created only by the
   CURRENT_TIMESTAMP default and no write edge
   sets one, so an explicit NULL (which beats a
   DEFAULT) is foreign even though the default
   guard reads only the declared dflt_value, the
   notnull guard scopes role/topic/task/body,
   text storage db-48 allows typeof null and the
   stamp facets db-53/55/56/57 skip it. */
#include <stdio.h>
#include <string.h>
#include "../src/db/null_created_guard_db58.h"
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
  tc_db_null_created_guard g;
  CHECK(tc_db_null_created_guard_check(NULL, &g)
        == TC_DB_NULL_CREATED_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_null_created_guard_check(empty, NULL)
        == TC_DB_NULL_CREATED_GUARD_EINVAL);
  CHECK(tc_db_null_created_guard_problems(NULL) == -1);
  /* No tables: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_null_created_guard_check(empty, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_NULL_CREATED_MISSING);
  CHECK(g.rooms == TC_DB_NULL_CREATED_MISSING);
  CHECK(g.tasks == TC_DB_NULL_CREATED_MISSING);
  CHECK(g.messages == TC_DB_NULL_CREATED_MISSING);
  CHECK(tc_db_null_created_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Stamped rows (default-stamped
     too) stay CLEAN; a second
     audit agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'stamped');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'stamped');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_created_guard_check(good, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(g.agents == TC_DB_NULL_CREATED_CLEAN);
  CHECK(g.rooms == TC_DB_NULL_CREATED_CLEAN);
  CHECK(g.tasks == TC_DB_NULL_CREATED_CLEAN);
  CHECK(g.messages == TC_DB_NULL_CREATED_CLEAN);
  CHECK(tc_db_null_created_guard_problems(&g) == 0);
  tc_db_null_created_guard g2;
  CHECK(tc_db_null_created_guard_check(good, &g2)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* One explicit NULL created in
     one table flips only that
     table; the rest stay CLEAN. */
  const char *null_sql[] = {
    "INSERT INTO agents(name,role,created)"
    " VALUES('b','r',NULL);",
    "INSERT INTO rooms(name,topic,created)"
    " VALUES('x','t',NULL);",
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'x',NULL);",
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x',NULL);"
  };
  for (size_t i = 0;
       i < sizeof null_sql / sizeof null_sql[0];
       i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    CHECK(sqlite3_exec(bad, null_sql[i],
                       NULL, NULL, NULL)
          == SQLITE_OK);
    CHECK(tc_db_null_created_guard_check(bad, &g)
          == TC_DB_NULL_CREATED_GUARD_OK);
    int verdicts[4] = { g.agents, g.rooms,
                        g.tasks, g.messages };
    for (size_t j = 0; j < 4; j++)
      CHECK(verdicts[j] == (j == i
          ? TC_DB_NULL_CREATED_WRONG
          : TC_DB_NULL_CREATED_CLEAN));
    CHECK(tc_db_null_created_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: malformed
     (db-53), '' (db-49/53) and
     blob/integer/real (db-48)
     created values are skipped; a
     real NULL beside them still
     flips. Integer/real need a
     non-TEXT-affinity spelling to
     stay non-text, so CAST-free
     blob plus text forms suffice
     beside the malformed rows. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created) VALUES"
    "('b','r','not-a-time'),('c','r',''),"
    "('d','r',x'32303236');"
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','not-a-time'),"
    "(1,1,'x',''),(1,1,'x',x'32303030');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_created_guard_check(iso, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(tc_db_null_created_guard_problems(&g) == 0);
  CHECK(sqlite3_exec(iso,
    "UPDATE rooms SET created=NULL WHERE id=1;",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_created_guard_check(iso, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(g.rooms == TC_DB_NULL_CREATED_WRONG);
  CHECK(tc_db_null_created_guard_problems(&g) == 1);
  sqlite3_close(iso);
  /* View table / table with no
     created column: WRONG, never
     clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW messages AS SELECT 1 AS id,"
    "NULL AS created;");
  CHECK(odd != NULL);
  CHECK(tc_db_null_created_guard_check(odd, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(g.messages == TC_DB_NULL_CREATED_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE tasks(id INTEGER);"
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "created TEXT);");
  CHECK(nocol != NULL);
  CHECK(tc_db_null_created_guard_check(nocol, &g)
        == TC_DB_NULL_CREATED_GUARD_OK);
  CHECK(g.tasks == TC_DB_NULL_CREATED_WRONG);
  CHECK(g.agents == TC_DB_NULL_CREATED_CLEAN);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-null-created-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-null-created-guard-ok\n");
  return 0;
}
