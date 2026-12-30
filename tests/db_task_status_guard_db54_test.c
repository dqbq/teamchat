/* db task-status guard test (db-54): every
   present TEXT tasks.status value must be in
   the closed stored vocabulary -- assigned
   (default), working/blocked/done (the
   task-status command), order (server kind
   marker) or received (page badge spelling).
   'banana' is stored as text (db-48), is not
   '' (db-49), is valid UTF-8 (db-50), holds
   no NUL (db-51) and no control (db-52), so
   only a vocabulary scan names it; readers
   bucket it nowhere. */
#include <stdio.h>
#include <string.h>
#include "../src/db/task_status_guard_db54.h"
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
  tc_db_task_status_guard g;
  CHECK(tc_db_task_status_guard_check(NULL, &g)
        == TC_DB_TASK_STATUS_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_task_status_guard_check(empty, NULL)
        == TC_DB_TASK_STATUS_GUARD_EINVAL);
  CHECK(tc_db_task_status_guard_problems(NULL) == -1);
  /* No tasks: MISSING, never clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_task_status_guard_check(empty, &g)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(g.tasks == TC_DB_TASK_STATUS_MISSING);
  CHECK(tc_db_task_status_guard_problems(&g) == 1);
  sqlite3_close(empty);
  /* Every known spelling stays CLEAN: the
     default plus working, blocked, done,
     order and received; a second audit
     agrees (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role) VALUES('db-54','engineer');"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,1,'default status');"
    "INSERT INTO tasks(room_id,agent_id,task,status) VALUES"
    "(1,1,'a','working'),(1,1,'b','blocked'),"
    "(1,1,'c','done'),(1,1,'d','order'),"
    "(1,1,'e','received'),(1,1,'f','assigned');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_task_status_guard_check(good, &g)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(g.tasks == TC_DB_TASK_STATUS_CLEAN);
  CHECK(tc_db_task_status_guard_problems(&g) == 0);
  tc_db_task_status_guard g2;
  CHECK(tc_db_task_status_guard_check(good, &g2)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* Foreign spellings other guards pass:
     free text, upper case, padded, a typo
     bucket and a suffixed known word -- all
     stored as text, non-empty, valid UTF-8,
     NUL- and control-free. */
  const char *bad_words[] = {
    "banana", "DONE", " done", "done ",
    "workign", "done!", "order2", ""
  };
  for (size_t i = 0;
       i < sizeof bad_words / sizeof bad_words[0];
       i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    char sql[256];
    snprintf(sql, sizeof sql,
      "INSERT INTO tasks(room_id,agent_id,task,status)"
      " VALUES(1,1,'x','%s');", bad_words[i]);
    CHECK(sqlite3_exec(bad, sql, NULL, NULL, NULL)
          == SQLITE_OK);
    CHECK(tc_db_task_status_guard_check(bad, &g)
          == TC_DB_TASK_STATUS_GUARD_OK);
    CHECK(g.tasks == TC_DB_TASK_STATUS_WRONG);
    CHECK(tc_db_task_status_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: NULL status (notnull/
     default) and blob status (db-48; TEXT
     affinity turns a bare integer into text,
     which is a vocabulary verdict, so only
     a blob proves the non-text skip) are
     not this guard's verdict. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO tasks(room_id,agent_id,task,status)"
    " VALUES(1,1,'iso',NULL),(1,1,'iso2',x'646f6e65');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_task_status_guard_check(iso, &g)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(g.tasks == TC_DB_TASK_STATUS_CLEAN);
  CHECK(tc_db_task_status_guard_problems(&g) == 0);
  sqlite3_close(iso);
  /* View / table with no status column:
     WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW tasks AS SELECT 1 AS id,"
    "'done' AS status;");
  CHECK(odd != NULL);
  CHECK(tc_db_task_status_guard_check(odd, &g)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(g.tasks == TC_DB_TASK_STATUS_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE tasks(id INTEGER);");
  CHECK(nocol != NULL);
  CHECK(tc_db_task_status_guard_check(nocol, &g)
        == TC_DB_TASK_STATUS_GUARD_OK);
  CHECK(g.tasks == TC_DB_TASK_STATUS_WRONG);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-task-status-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-task-status-guard-ok\n");
  return 0;
}
