/* db extra-index guard module test (db-19): canonical
   tables are CLEAN only as real tables carrying no index
   beyond the ones db.c intends; a missing table reads
   MISSING, and a same-name view or any extra index --
   created, UNIQUE-constraint autoindex, partial, or
   expression -- reads WRONG. A missing required index is
   the index guard's problem, not double-counted here,
   and indexes on unrelated tables do not taint verdicts. */
#include <stdio.h>
#include <string.h>
#include "../src/db/extra_index_guard.h"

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

/* Exactly the schema db.c creates, indexes included. */
static const char *TABLES =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
  "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "task TEXT NOT NULL,status TEXT DEFAULT 'assigned',"
  "created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  "room_id INTEGER REFERENCES rooms(id),"
  "agent_id INTEGER REFERENCES agents(id),"
  "body TEXT NOT NULL,"
  "created TEXT DEFAULT CURRENT_TIMESTAMP,"
  "reply_to INTEGER DEFAULT 0);"
  "CREATE INDEX idx_messages_room ON messages(room_id,id);"
  "CREATE INDEX idx_tasks_room ON tasks(room_id,id);"
  "CREATE INDEX idx_members_agent ON members(agent_id);";

int main(void) {
  tc_db_extra_index_guard g;

  /* Argument guards. */
  CHECK(tc_db_extra_index_guard_check(NULL, &g)
        == TC_DB_EXTRA_INDEX_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_extra_index_guard_check(empty, NULL)
        == TC_DB_EXTRA_INDEX_GUARD_EINVAL);
  CHECK(tc_db_extra_index_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_extra_index_guard_check(empty, &g)
        == TC_DB_EXTRA_INDEX_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_INDEX_MISSING);
  CHECK(g.rooms == TC_DB_EXTRA_INDEX_MISSING);
  CHECK(g.members == TC_DB_EXTRA_INDEX_MISSING);
  CHECK(g.tasks == TC_DB_EXTRA_INDEX_MISSING);
  CHECK(g.messages == TC_DB_EXTRA_INDEX_MISSING);
  CHECK(tc_db_extra_index_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Canonical schema: all CLEAN. An index on an unrelated
     table is not this guard's concern, and dropping a
     required index stays the index guard's problem --
     messages still reads CLEAN here, not double-counted. */
  sqlite3 *good = open_mem(TABLES);
  CHECK(good != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(good,
    "CREATE TABLE scratch(id INTEGER PRIMARY KEY,note TEXT);"
    "CREATE UNIQUE INDEX scratch_note ON scratch(note);"
    "DROP INDEX idx_messages_room;",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_extra_index_guard_check(good, &g)
        == TC_DB_EXTRA_INDEX_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.rooms == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.members == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.tasks == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.messages == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(tc_db_extra_index_guard_problems(&g) == 0);
  /* Read-only: a second audit sees the same verdicts. */
  tc_db_extra_index_guard g2;
  CHECK(tc_db_extra_index_guard_check(good, &g2)
        == TC_DB_EXTRA_INDEX_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Extras every facet guard would pass: a UNIQUE index
     rejecting duplicate bodies, a partial index, an
     expression index, and a tasks view. */
  sqlite3 *bad = open_mem(TABLES);
  CHECK(bad != NULL);
  CHECK(sqlite3_exec(bad,
    "CREATE UNIQUE INDEX msg_body_uq ON messages(body);"
    "CREATE INDEX rooms_topic_idx ON rooms(topic)"
    " WHERE topic<>'';"
    "CREATE INDEX agents_role_expr ON agents(lower(role));"
    "DROP TABLE tasks;"
    "CREATE VIEW tasks AS SELECT 1 AS id;",
    NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_extra_index_guard_check(bad, &g)
        == TC_DB_EXTRA_INDEX_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.members == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.tasks == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.messages == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(tc_db_extra_index_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Extra UNIQUE constraints mint autoindexes: agents(role)
     beside name, rooms(topic), and members reversed-pair.
     (An identical twin UNIQUE would mint nothing: SQLite
     dedupes it into the intended autoindex, so it is not
     a hole and must not read as extra.) */
  sqlite3 *autoix = open_mem(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE,role TEXT UNIQUE);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE,topic TEXT UNIQUE);"
    "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
    "PRIMARY KEY(room_id,agent_id),UNIQUE(agent_id,room_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,body TEXT);");
  CHECK(autoix != NULL);
  CHECK(tc_db_extra_index_guard_check(autoix, &g)
        == TC_DB_EXTRA_INDEX_GUARD_OK);
  CHECK(g.agents == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.rooms == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.members == TC_DB_EXTRA_INDEX_WRONG);
  CHECK(g.tasks == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(g.messages == TC_DB_EXTRA_INDEX_CLEAN);
  CHECK(tc_db_extra_index_guard_problems(&g) == 3);
  sqlite3_close(autoix);

  if (fails) { printf("db-extra-index-guard FAIL %d\n", fails); return 1; }
  printf("db-extra-index-guard-ok\n");
  return 0;
}
