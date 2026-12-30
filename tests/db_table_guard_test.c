/* db table guard module test (db-01): the five tables db.c
   creates are reported PRESENT only as real tables with exact
   columns/types/primary-key slots in exact order; a missing
   table reads MISSING, a same-name view or wrong/missing/extra
   column reads WRONG, and a table-less database reports all
   MISSING, not an error. */
#include <stdio.h>
#include <string.h>
#include "../src/db/table_guard.h"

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

/* Exactly the schema db.c leaves behind, reply_to migration
   included (it lands last, after created). */
static const char *SCHEMA =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
  " name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
  " created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
  " name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
  " created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),"
  " PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  " room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),task TEXT NOT NULL,"
  " status TEXT DEFAULT 'assigned',"
  " created TEXT DEFAULT CURRENT_TIMESTAMP);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  " room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),body TEXT NOT NULL,"
  " created TEXT DEFAULT CURRENT_TIMESTAMP,"
  " reply_to INTEGER DEFAULT 0);";

int main(void) {
  tc_db_table_guard g;

  /* Argument guards. */
  CHECK(tc_db_table_guard_check(NULL, &g)
        == TC_DB_TABLE_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_table_guard_check(empty, NULL)
        == TC_DB_TABLE_GUARD_EINVAL);
  CHECK(tc_db_table_guard_problems(NULL) == -1);

  /* No tables at all: all MISSING, not an error, no stale data. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_table_guard_check(empty, &g)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(g.agents == TC_DB_TABLE_MISSING);
  CHECK(g.rooms == TC_DB_TABLE_MISSING);
  CHECK(g.members == TC_DB_TABLE_MISSING);
  CHECK(g.tasks == TC_DB_TABLE_MISSING);
  CHECK(g.messages == TC_DB_TABLE_MISSING);
  CHECK(tc_db_table_guard_problems(&g) == 5);
  sqlite3_close(empty);

  /* Exact db.c schema: all PRESENT, zero problems. */
  sqlite3 *good = open_mem(SCHEMA);
  CHECK(good != NULL);
  CHECK(tc_db_table_guard_check(good, &g)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(g.agents == TC_DB_TABLE_PRESENT);
  CHECK(g.rooms == TC_DB_TABLE_PRESENT);
  CHECK(g.members == TC_DB_TABLE_PRESENT);
  CHECK(g.tasks == TC_DB_TABLE_PRESENT);
  CHECK(g.messages == TC_DB_TABLE_PRESENT);
  CHECK(tc_db_table_guard_problems(&g) == 0);
  /* Read-only: a second audit sees exactly the same verdicts. */
  tc_db_table_guard g2;
  CHECK(tc_db_table_guard_check(good, &g2)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Declared-type case is not a difference: SQLite preserves
     the written case, and lower-case text is the same type. */
  sqlite3 *lower = open_mem(
      "CREATE TABLE agents(id integer PRIMARY KEY,name text,"
      " role text,created text);");
  CHECK(lower != NULL);
  CHECK(tc_db_table_guard_check(lower, &g)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(g.agents == TC_DB_TABLE_PRESENT);
  CHECK(g.rooms == TC_DB_TABLE_MISSING);
  sqlite3_close(lower);

  /* Impostors CREATE TABLE IF NOT EXISTS would keep: a view
     with the right column names, a pre-migration messages
     without reply_to, a members key in the wrong slot order,
     and a tasks table with an extra column. */
  sqlite3 *bad = open_mem(
      "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT,"
      " role TEXT,created TEXT);"
      "CREATE VIEW rooms AS SELECT 1 AS id,'x' AS name,"
      " 'y' AS topic,'z' AS created;"
      "CREATE TABLE members(room_id INTEGER,agent_id INTEGER,"
      " PRIMARY KEY(agent_id,room_id));"
      "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
      " room_id INTEGER,agent_id INTEGER,task TEXT,"
      " status TEXT,created TEXT,extra TEXT);"
      "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
      " room_id INTEGER,agent_id INTEGER,body TEXT,"
      " created TEXT);");
  CHECK(bad != NULL);
  CHECK(tc_db_table_guard_check(bad, &g)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(g.agents == TC_DB_TABLE_PRESENT);
  CHECK(g.rooms == TC_DB_TABLE_WRONG);
  CHECK(g.members == TC_DB_TABLE_WRONG);
  CHECK(g.tasks == TC_DB_TABLE_WRONG);
  CHECK(g.messages == TC_DB_TABLE_WRONG);
  CHECK(tc_db_table_guard_problems(&g) == 4);
  sqlite3_close(bad);

  /* Wrong declared type and a dropped primary key are WRONG,
     not close enough. */
  sqlite3 *off = open_mem(
      "CREATE TABLE agents(id TEXT PRIMARY KEY,name TEXT,"
      " role TEXT,created TEXT);"
      "CREATE TABLE rooms(id INTEGER,name TEXT,topic TEXT,"
      " created TEXT);");
  CHECK(off != NULL);
  CHECK(tc_db_table_guard_check(off, &g)
        == TC_DB_TABLE_GUARD_OK);
  CHECK(g.agents == TC_DB_TABLE_WRONG);
  CHECK(g.rooms == TC_DB_TABLE_WRONG);
  sqlite3_close(off);

  if (fails) { printf("db-table-guard FAIL %d\n", fails); return 1; }
  printf("db-table-guard-ok\n");
  return 0;
}
