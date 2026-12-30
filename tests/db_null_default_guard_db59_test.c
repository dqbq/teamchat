/* db null-default guard test (db-59): no task
   may store status NULL and no message may
   store reply_to NULL. db.c stamps both only
   by their defaults ('assigned' / 0) and no
   write edge sets either NULL, so an explicit
   NULL (which beats a DEFAULT) is foreign even
   though the default guard reads only the
   declared dflt_value, the notnull guard
   scopes role/topic/task/body, task status
   db-54 skips a NULL and the reply facets
   COALESCE or bound-compare past it. */
#include <stdio.h>
#include <string.h>
#include "../src/db/null_default_guard_db59.h"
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
  "INSERT INTO agents(name,role) VALUES('a','r');"
  "INSERT INTO rooms(name,topic) VALUES('lab','t');";
int main(void) {
  tc_db_null_default_guard g;
  CHECK(tc_db_null_default_guard_check(NULL, &g)
        == TC_DB_NULL_DEFAULT_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_null_default_guard_check(empty, NULL)
        == TC_DB_NULL_DEFAULT_GUARD_EINVAL);
  CHECK(tc_db_null_default_guard_problems(NULL) == -1);
  /* No tables: all MISSING,
     never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_null_default_guard_check(empty, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(g.tasks_status == TC_DB_NULL_DEFAULT_MISSING);
  CHECK(g.messages_reply_to == TC_DB_NULL_DEFAULT_MISSING);
  CHECK(tc_db_null_default_guard_problems(&g) == 2);
  sqlite3_close(empty);
  /* Default-stamped rows stay
     CLEAN; a second audit agrees
     (read-only). Explicit vocab
     status and reply_to=0/parent
     rows stay CLEAN too. */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'defaulted');"
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'working','working');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'defaulted');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'reply',1);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_default_guard_check(good, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(g.tasks_status == TC_DB_NULL_DEFAULT_CLEAN);
  CHECK(g.messages_reply_to == TC_DB_NULL_DEFAULT_CLEAN);
  CHECK(tc_db_null_default_guard_problems(&g) == 0);
  tc_db_null_default_guard g2;
  CHECK(tc_db_null_default_guard_check(good, &g2)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* One explicit NULL in one
     column flips only that
     column; the other stays
     CLEAN. Both NULL: 2. */
  const char *null_sql[] = {
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'x',NULL);",
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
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
    CHECK(tc_db_null_default_guard_check(bad, &g)
          == TC_DB_NULL_DEFAULT_GUARD_OK);
    int verdicts[2] = { g.tasks_status,
                        g.messages_reply_to };
    for (size_t j = 0; j < 2; j++)
      CHECK(verdicts[j] == (j == i
          ? TC_DB_NULL_DEFAULT_WRONG
          : TC_DB_NULL_DEFAULT_CLEAN));
    CHECK(tc_db_null_default_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: unknown
     status word (db-54), ''
     status, blob status (db-48),
     dangling/negative reply_to
     (orphan audit) and text
     reply_to are skipped; a real
     NULL beside them still flips. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO tasks(room_id,agent_id,task,status) VALUES"
    "(1,1,'x','bogus'),(1,1,'x',''),"
    "(1,1,'x',x'626f677573');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'x',999),(1,1,'x',-1),"
    "(1,1,'x','junk');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_default_guard_check(iso, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(tc_db_null_default_guard_problems(&g) == 0);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'x',NULL);"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'x',NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_default_guard_check(iso, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(g.tasks_status == TC_DB_NULL_DEFAULT_WRONG);
  CHECK(g.messages_reply_to == TC_DB_NULL_DEFAULT_WRONG);
  CHECK(tc_db_null_default_guard_problems(&g) == 2);
  sqlite3_close(iso);
  /* View table / table with no
     readable column: WRONG,
     never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW tasks AS SELECT 1 AS id,"
    "NULL AS status;");
  CHECK(odd != NULL);
  CHECK(tc_db_null_default_guard_check(odd, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(g.tasks_status == TC_DB_NULL_DEFAULT_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE messages(id INTEGER);"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "status TEXT);");
  CHECK(nocol != NULL);
  CHECK(tc_db_null_default_guard_check(nocol, &g)
        == TC_DB_NULL_DEFAULT_GUARD_OK);
  CHECK(g.messages_reply_to == TC_DB_NULL_DEFAULT_WRONG);
  CHECK(g.tasks_status == TC_DB_NULL_DEFAULT_CLEAN);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-null-default-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-null-default-guard-ok\n");
  return 0;
}
