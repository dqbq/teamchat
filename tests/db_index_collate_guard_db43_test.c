/* db index-collate guard module
   test (db-43): no canonical index
   may carry a non-BINARY key
   collation, which db.c never
   declared. The index guard reads
   name/unique/columns but never key
   collation, the extra-index and
   partial guards match by name /
   partial flag alone, the DESC
   guard reads only the desc flag
   and the collate guard scans only
   CREATE TABLE text, so the
   index_xinfo coll column is the
   evidence only this guard reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/index_collate_guard_db43.h"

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
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

static const char *TABLES =
  "CREATE TABLE members(room_id INTEGER,"
  "agent_id INTEGER,"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER,agent_id INTEGER,"
  "task TEXT NOT NULL);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER,agent_id INTEGER,"
  "body TEXT NOT NULL);";

int main(void) {
  tc_db_index_collate_guard g;

  /* Argument guards. */
  CHECK(tc_db_index_collate_guard_check(NULL, &g)
        == TC_DB_INDEX_COLLATE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_index_collate_guard_check(empty, NULL)
        == TC_DB_INDEX_COLLATE_GUARD_EINVAL);
  CHECK(tc_db_index_collate_guard_problems(NULL)
        == -1);

  /* No tables at all: every index
     MISSING, not clean, and the
     pre-filled struct carries no
     stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_index_collate_guard_check(empty, &g)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(g.messages_room
        == TC_DB_INDEX_COLLATE_MISSING);
  CHECK(g.tasks_room
        == TC_DB_INDEX_COLLATE_MISSING);
  CHECK(g.members_agent
        == TC_DB_INDEX_COLLATE_MISSING);
  CHECK(tc_db_index_collate_guard_problems(&g) == 3);
  sqlite3_close(empty);

  /* Canonical three, BINARY as db.c
     declares (one spelled COLLATE
     binary explicitly, lower case):
     clean, and a second audit agrees
     exactly (read-only). */
  char good_sql[1024];
  snprintf(good_sql, sizeof good_sql, "%s"
    "CREATE INDEX idx_messages_room"
    " ON messages(room_id,id);"
    "CREATE INDEX idx_tasks_room"
    " ON tasks(room_id COLLATE binary,"
    "id COLLATE BINARY);"
    "CREATE INDEX idx_members_agent"
    " ON members(agent_id);", TABLES);
  sqlite3 *good = open_mem(good_sql);
  CHECK(good != NULL);
  CHECK(tc_db_index_collate_guard_check(good, &g)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(g.messages_room
        == TC_DB_INDEX_COLLATE_CLEAN);
  CHECK(g.tasks_room
        == TC_DB_INDEX_COLLATE_CLEAN);
  CHECK(g.members_agent
        == TC_DB_INDEX_COLLATE_CLEAN);
  CHECK(tc_db_index_collate_guard_problems(&g) == 0);
  tc_db_index_collate_guard g2;
  CHECK(tc_db_index_collate_guard_check(good, &g2)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors the other guards pass:
     messages NOCASE on one key,
     tasks RTRIM on both, members
     absent, so three problems. */
  char bad_sql[1024];
  snprintf(bad_sql, sizeof bad_sql, "%s"
    "CREATE INDEX idx_messages_room"
    " ON messages(room_id COLLATE NOCASE,id);"
    "CREATE INDEX idx_tasks_room"
    " ON tasks(room_id COLLATE RTRIM,"
    "id COLLATE RTRIM);", TABLES);
  sqlite3 *bad = open_mem(bad_sql);
  CHECK(bad != NULL);
  CHECK(tc_db_index_collate_guard_check(bad, &g)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(g.messages_room
        == TC_DB_INDEX_COLLATE_WRONG);
  CHECK(g.tasks_room
        == TC_DB_INDEX_COLLATE_WRONG);
  CHECK(g.members_agent
        == TC_DB_INDEX_COLLATE_MISSING);
  CHECK(tc_db_index_collate_guard_problems(&g) == 3);
  sqlite3_close(bad);

  /* Case-insensitive name, facet
     isolation and wrong-table squat:
     IDX_MESSAGES_ROOM BINARY is
     judged clean, a UNIQUE partial
     DESC index on wrong columns but
     BINARY is the index/partial/DESC
     guards' fault, not this one's,
     and idx_members_agent squatting
     NOCASE on tasks does not satisfy
     members. */
  char mixed_sql[1024];
  snprintf(mixed_sql, sizeof mixed_sql, "%s"
    "CREATE INDEX IDX_MESSAGES_ROOM"
    " ON messages(room_id,id);"
    "CREATE UNIQUE INDEX idx_tasks_room"
    " ON tasks(task DESC) WHERE id>0;"
    "CREATE INDEX idx_members_agent"
    " ON tasks(agent_id COLLATE NOCASE);",
    TABLES);
  sqlite3 *mixed = open_mem(mixed_sql);
  CHECK(mixed != NULL);
  CHECK(tc_db_index_collate_guard_check(mixed, &g)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(g.messages_room
        == TC_DB_INDEX_COLLATE_CLEAN);
  CHECK(g.tasks_room
        == TC_DB_INDEX_COLLATE_CLEAN);
  CHECK(g.members_agent
        == TC_DB_INDEX_COLLATE_MISSING);
  CHECK(tc_db_index_collate_guard_problems(&g) == 1);
  sqlite3_close(mixed);

  /* A COLLATE index under another
     name is the extra-index guard's
     count, not this one's: canonical
     three BINARY stay clean beside
     it. */
  char extra_sql[1024];
  snprintf(extra_sql, sizeof extra_sql, "%s"
    "CREATE INDEX idx_messages_room"
    " ON messages(room_id,id);"
    "CREATE INDEX idx_tasks_room"
    " ON tasks(room_id,id);"
    "CREATE INDEX idx_members_agent"
    " ON members(agent_id);"
    "CREATE INDEX idx_messages_body"
    " ON messages(body COLLATE NOCASE);",
    TABLES);
  sqlite3 *extra = open_mem(extra_sql);
  CHECK(extra != NULL);
  CHECK(tc_db_index_collate_guard_check(extra, &g)
        == TC_DB_INDEX_COLLATE_GUARD_OK);
  CHECK(tc_db_index_collate_guard_problems(&g) == 0);
  sqlite3_close(extra);

  if (fails) {
    printf("db-index-collate-guard FAIL %d\n",
           fails);
    return 1;
  }
  printf("db-index-collate-guard-ok\n");
  return 0;
}
