/* db index guard module test (db-01): the three indexes db.c
   creates are reported PRESENT only with exact columns in exact
   order and non-unique; a dropped index reads MISSING, a same-name
   impostor (wrong/reversed/extra columns, or UNIQUE) reads WRONG,
   and a table-less database reports all MISSING, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/index_guard.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_mem(const char *schema) {
  sqlite3 *db = NULL;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK) return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err) != SQLITE_OK) {
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

static const char *TABLES =
  "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
  " PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,room_id INTEGER,"
  " agent_id INTEGER,task TEXT);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,room_id INTEGER,"
  " agent_id INTEGER,body TEXT);";

int main(void) {
  tc_db_index_guard g;

  /* Argument guards. */
  CHECK(tc_db_index_guard_check(NULL, &g) == TC_DB_INDEX_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_index_guard_check(empty, NULL)
        == TC_DB_INDEX_GUARD_EINVAL);
  CHECK(tc_db_index_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_index_guard_check(empty, &g) == TC_DB_INDEX_GUARD_OK);
  CHECK(g.messages_room == TC_DB_INDEX_MISSING);
  CHECK(g.tasks_room == TC_DB_INDEX_MISSING);
  CHECK(g.members_agent == TC_DB_INDEX_MISSING);
  CHECK(tc_db_index_guard_problems(&g) == 3);
  sqlite3_close(empty);

  /* Exact db.c schema: all PRESENT, zero problems. The members
     primary key autoindex must not confuse the agent lookup. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(good,
      "CREATE INDEX idx_messages_room ON messages(room_id,id);"
      "CREATE INDEX idx_tasks_room ON tasks(room_id,id);"
      "CREATE INDEX idx_members_agent ON members(agent_id);",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_index_guard_check(good, &g) == TC_DB_INDEX_GUARD_OK);
  CHECK(g.messages_room == TC_DB_INDEX_PRESENT);
  CHECK(g.tasks_room == TC_DB_INDEX_PRESENT);
  CHECK(g.members_agent == TC_DB_INDEX_PRESENT);
  CHECK(tc_db_index_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_index_guard g2;
  CHECK(tc_db_index_guard_check(good, &g2) == TC_DB_INDEX_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* One dropped, one reversed columns, one UNIQUE impostor:
     CREATE INDEX IF NOT EXISTS in db.c would keep all three. */
  sqlite3 *bad = open_mem(TABLES);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
      "CREATE INDEX idx_tasks_room ON tasks(id,room_id);"
      "CREATE UNIQUE INDEX idx_members_agent ON members(agent_id);",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_index_guard_check(bad, &g) == TC_DB_INDEX_GUARD_OK);
  CHECK(g.messages_room == TC_DB_INDEX_MISSING);
  CHECK(g.tasks_room == TC_DB_INDEX_WRONG);
  CHECK(g.members_agent == TC_DB_INDEX_WRONG);
  CHECK(tc_db_index_guard_problems(&g) == 3);
  sqlite3_close(bad);

  /* Extra trailing column and single-column prefix are WRONG,
     not close enough: neither serves the (room_id,id) listing
     ordering the index exists for. */
  sqlite3 *off = open_mem(TABLES);
  CHECK(off != NULL);
  CHECK(sqlite3_exec(off,
      "CREATE INDEX idx_messages_room"
      " ON messages(room_id,id,agent_id);"
      "CREATE INDEX idx_tasks_room ON tasks(room_id);"
      "CREATE INDEX idx_members_agent ON members(agent_id,room_id);",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_index_guard_check(off, &g) == TC_DB_INDEX_GUARD_OK);
  CHECK(g.messages_room == TC_DB_INDEX_WRONG);
  CHECK(g.tasks_room == TC_DB_INDEX_WRONG);
  CHECK(g.members_agent == TC_DB_INDEX_WRONG);
  CHECK(tc_db_index_guard_problems(&g) == 3);
  sqlite3_close(off);

  if (fails) { printf("db-index-guard FAIL %d\n", fails); return 1; }
  printf("db-index-guard-ok\n");
  return 0;
}
