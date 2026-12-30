/* db null-reference guard test (db-60): no row in
   members/tasks/messages may store room_id or
   agent_id NULL. Every write edge refuses a
   non-positive room/agent id, yet the references
   are declared nullable and a NULL foreign key is
   exempt from foreign_key_check; the orphan audit
   counts such a row only conflated with a dangling
   reference, so no verdict named the stored NULL
   itself. NULL reply_to stays healthy (db-13). */
#include <stdio.h>
#include <string.h>
#include "../src/db/null_reference_guard_db60.h"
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
static void verdicts_of(tc_db_null_reference_guard *g, int v[6]) {
  v[0] = g->members_room; v[1] = g->members_agent;
  v[2] = g->tasks_room; v[3] = g->tasks_agent;
  v[4] = g->messages_room; v[5] = g->messages_agent;
}
int main(void) {
  tc_db_null_reference_guard g;
  CHECK(tc_db_null_reference_guard_check(NULL, &g)
        == TC_DB_NULL_REFERENCE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_null_reference_guard_check(empty, NULL)
        == TC_DB_NULL_REFERENCE_GUARD_EINVAL);
  CHECK(tc_db_null_reference_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never
     clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_null_reference_guard_check(empty, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  int v[6]; verdicts_of(&g, v);
  for (size_t i = 0; i < 6; i++)
    CHECK(v[i] == TC_DB_NULL_REFERENCE_MISSING);
  CHECK(tc_db_null_reference_guard_problems(&g) == 6);
  sqlite3_close(empty);
  /* Parent-naming rows stay CLEAN;
     a NULL reply_to opener (db-13
     legacy) and a second audit
     agree (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task) VALUES(1,1,'t');"
    "INSERT INTO messages(room_id,agent_id,body,reply_to)"
    " VALUES(1,1,'hi',NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_reference_guard_check(good, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  verdicts_of(&g, v);
  for (size_t i = 0; i < 6; i++)
    CHECK(v[i] == TC_DB_NULL_REFERENCE_CLEAN);
  CHECK(tc_db_null_reference_guard_problems(&g) == 0);
  tc_db_null_reference_guard g2;
  CHECK(tc_db_null_reference_guard_check(good, &g2)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* One explicit NULL reference in
     one column flips only that
     column; the rest stay CLEAN. */
  const char *null_sql[] = {
    "INSERT INTO members VALUES(NULL,1);",
    "INSERT INTO members VALUES(1,NULL);",
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(NULL,1,'x');",
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(1,NULL,'x');",
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(NULL,1,'x');",
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,NULL,'x');"
  };
  for (size_t i = 0;
       i < sizeof null_sql / sizeof null_sql[0]; i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    CHECK(sqlite3_exec(bad, null_sql[i],
                       NULL, NULL, NULL) == SQLITE_OK);
    CHECK(tc_db_null_reference_guard_check(bad, &g)
          == TC_DB_NULL_REFERENCE_GUARD_OK);
    verdicts_of(&g, v);
    for (size_t j = 0; j < 6; j++)
      CHECK(v[j] == (j == i
          ? TC_DB_NULL_REFERENCE_WRONG
          : TC_DB_NULL_REFERENCE_CLEAN));
    CHECK(tc_db_null_reference_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: dangling (99)
     and non-integer references are
     the orphan/FK verdict, skipped
     here; a real NULL beside them
     still flips only its column. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO members VALUES(99,99);"
    "INSERT INTO tasks(room_id,agent_id,task)"
    " VALUES(99,'x','t');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES('x',99,'b');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_reference_guard_check(iso, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  CHECK(tc_db_null_reference_guard_problems(&g) == 0);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO members VALUES(NULL,NULL);",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_null_reference_guard_check(iso, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  CHECK(g.members_room == TC_DB_NULL_REFERENCE_WRONG);
  CHECK(g.members_agent == TC_DB_NULL_REFERENCE_WRONG);
  CHECK(tc_db_null_reference_guard_problems(&g) == 2);
  sqlite3_close(iso);
  /* View table / table with no
     reference column: WRONG,
     never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW messages AS SELECT 1 AS id,"
    "NULL AS room_id,1 AS agent_id;");
  CHECK(odd != NULL);
  CHECK(tc_db_null_reference_guard_check(odd, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  CHECK(g.messages_room == TC_DB_NULL_REFERENCE_WRONG);
  CHECK(g.messages_agent == TC_DB_NULL_REFERENCE_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE tasks(id INTEGER);"
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER);");
  CHECK(nocol != NULL);
  CHECK(tc_db_null_reference_guard_check(nocol, &g)
        == TC_DB_NULL_REFERENCE_GUARD_OK);
  CHECK(g.tasks_room == TC_DB_NULL_REFERENCE_WRONG);
  CHECK(g.tasks_agent == TC_DB_NULL_REFERENCE_WRONG);
  CHECK(g.members_room == TC_DB_NULL_REFERENCE_CLEAN);
  CHECK(g.members_agent == TC_DB_NULL_REFERENCE_CLEAN);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-null-reference-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-null-reference-guard-ok\n");
  return 0;
}
