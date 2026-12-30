/* db fk guard module test (db-02): members/tasks/messages are
   PRESENT only as real tables declaring exactly room_id ->
   rooms(id) and agent_id -> agents(id), NO ACTION both ways;
   a missing table reads MISSING, a same-name view, a table
   without references, a wrong parent, a CASCADE action, a
   column-less reference or an extra reference reads WRONG,
   and a table-less database reports all MISSING, not an
   error. Declaration order is not part of the contract. */
#include <stdio.h>
#include <string.h>
#include "../src/db/fk_guard.h"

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

/* Parents plus exactly the references db.c declares. */
static const char *PARENTS =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT);";

int main(void) {
  tc_db_fk_guard g;

  /* Argument guards. */
  CHECK(tc_db_fk_guard_check(NULL, &g) == TC_DB_FK_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_fk_guard_check(empty, NULL)
        == TC_DB_FK_GUARD_EINVAL);
  CHECK(tc_db_fk_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_fk_guard_check(empty, &g) == TC_DB_FK_GUARD_OK);
  CHECK(g.members == TC_DB_FK_MISSING);
  CHECK(g.tasks == TC_DB_FK_MISSING);
  CHECK(g.messages == TC_DB_FK_MISSING);
  CHECK(tc_db_fk_guard_problems(&g) == 3);
  sqlite3_close(empty);

  /* Exact db.c references: all PRESENT, zero problems. Tasks
     declares agent before room: order must not matter. */
  char schema[1024];
  snprintf(schema, sizeof schema, "%s"
    "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
    " agent_id INTEGER REFERENCES agents(id),"
    " PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " agent_id INTEGER REFERENCES agents(id),"
    " room_id INTEGER REFERENCES rooms(id),task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " room_id INTEGER REFERENCES rooms(id),"
    " agent_id INTEGER REFERENCES agents(id),body TEXT);",
    PARENTS);
  sqlite3 *good = open_mem(schema);
  CHECK(good != NULL);
  CHECK(tc_db_fk_guard_check(good, &g) == TC_DB_FK_GUARD_OK);
  CHECK(g.members == TC_DB_FK_PRESENT);
  CHECK(g.tasks == TC_DB_FK_PRESENT);
  CHECK(g.messages == TC_DB_FK_PRESENT);
  CHECK(tc_db_fk_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_fk_guard g2;
  CHECK(tc_db_fk_guard_check(good, &g2) == TC_DB_FK_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors CREATE TABLE IF NOT EXISTS would keep: a view,
     a table with no references at all (foreign_keys=ON then
     enforces nothing), and references swapped to the wrong
     parents. */
  snprintf(schema, sizeof schema, "%s"
    "CREATE VIEW members AS SELECT 1 AS room_id,2 AS agent_id;"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " room_id INTEGER,agent_id INTEGER,task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " room_id INTEGER REFERENCES agents(id),"
    " agent_id INTEGER REFERENCES rooms(id),body TEXT);",
    PARENTS);
  sqlite3 *bad = open_mem(schema);
  CHECK(bad != NULL);
  CHECK(tc_db_fk_guard_check(bad, &g) == TC_DB_FK_GUARD_OK);
  CHECK(g.members == TC_DB_FK_WRONG);
  CHECK(g.tasks == TC_DB_FK_WRONG);
  CHECK(g.messages == TC_DB_FK_WRONG);
  CHECK(tc_db_fk_guard_problems(&g) == 3);
  sqlite3_close(bad);

  /* Near misses are WRONG, not close enough: CASCADE delete,
     a column-less REFERENCES rooms, and a third reference
     beside the required pair. */
  snprintf(schema, sizeof schema, "%s"
    "CREATE TABLE members(room_id INTEGER"
    " REFERENCES rooms(id) ON DELETE CASCADE,"
    " agent_id INTEGER REFERENCES agents(id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    " room_id INTEGER REFERENCES rooms,"
    " agent_id INTEGER REFERENCES agents(id),task TEXT);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    " room_id INTEGER REFERENCES rooms(id),"
    " agent_id INTEGER REFERENCES agents(id),"
    " reply_to INTEGER REFERENCES messages(id),body TEXT);",
    PARENTS);
  sqlite3 *off = open_mem(schema);
  CHECK(off != NULL);
  CHECK(tc_db_fk_guard_check(off, &g) == TC_DB_FK_GUARD_OK);
  CHECK(g.members == TC_DB_FK_WRONG);
  CHECK(g.tasks == TC_DB_FK_WRONG);
  CHECK(g.messages == TC_DB_FK_WRONG);
  sqlite3_close(off);

  if (fails) { printf("db-fk-guard FAIL %d\n", fails); return 1; }
  printf("db-fk-guard-ok\n");
  return 0;
}
