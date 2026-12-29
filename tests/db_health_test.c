/* db health module test (db-02): orphan rows that JOIN-based
   listings hide are counted exactly, NULL parents included;
   a clean database totals zero; an old database with no
   declared foreign keys still reports orphans even though
   foreign_key_check sees nothing. */
#include <stdio.h>
#include <string.h>
#include "../src/db/health.h"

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

static const char *SCHEMA_FK =
  "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT);"
  "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT);"
  "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),"
  " PRIMARY KEY(room_id,agent_id));"
  "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
  " room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),task TEXT);"
  "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
  " room_id INTEGER REFERENCES rooms(id),"
  " agent_id INTEGER REFERENCES agents(id),body TEXT);"
  "INSERT INTO agents VALUES(1,'prover');"
  "INSERT INTO rooms VALUES(1,'lab');";

int main(void) {
  tc_db_health h;

  /* Argument guards. */
  CHECK(tc_db_health_check(NULL, &h) == TC_DB_HEALTH_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_health_check(empty, NULL) == TC_DB_HEALTH_EINVAL);
  CHECK(tc_db_health_total(NULL) == -1);

  /* Missing tables: error, and *out carries no stale numbers. */
  memset(&h, 7, sizeof h);
  CHECK(tc_db_health_check(empty, &h) == TC_DB_HEALTH_ESQLITE);
  CHECK(tc_db_health_total(&h) == 0);
  sqlite3_close(empty);

  /* Clean database totals zero. */
  sqlite3 *clean = open_mem(SCHEMA_FK);
  CHECK(clean != NULL);
  char *err = NULL;
  CHECK(sqlite3_exec(clean,
      "INSERT INTO messages(room_id,agent_id,body) VALUES(1,1,'hi');"
      "INSERT INTO tasks(room_id,agent_id,task) VALUES(1,1,'t');"
      "INSERT INTO members VALUES(1,1);",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_health_check(clean, &h) == TC_DB_HEALTH_OK);
  CHECK(tc_db_health_total(&h) == 0);
  sqlite3_close(clean);

  /* Orphans, foreign_keys enforcement off (the default), as in
     a database written before the pragma was applied. */
  sqlite3 *db = open_mem(SCHEMA_FK);
  CHECK(db != NULL);
  CHECK(sqlite3_exec(db,
      "INSERT INTO messages(room_id,agent_id,body) VALUES(1,1,'ok');"
      "INSERT INTO messages(room_id,agent_id,body) VALUES(99,1,'r');"
      "INSERT INTO messages(room_id,agent_id,body) VALUES(1,99,'a');"
      "INSERT INTO messages(room_id,agent_id,body)"
      " VALUES(NULL,NULL,'n');"
      "INSERT INTO tasks(room_id,agent_id,task) VALUES(99,99,'both');"
      "INSERT INTO tasks(room_id,agent_id,task) VALUES(1,NULL,'n');"
      "INSERT INTO members VALUES(99,1);"
      "INSERT INTO members VALUES(1,99);",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(tc_db_health_check(db, &h) == TC_DB_HEALTH_OK);
  CHECK(h.orphan_messages_room == 2);   /* 99 and NULL */
  CHECK(h.orphan_messages_agent == 2);  /* 99 and NULL */
  CHECK(h.orphan_tasks_room == 1);
  CHECK(h.orphan_tasks_agent == 2);     /* 99 and NULL */
  CHECK(h.orphan_members_room == 1);
  CHECK(h.orphan_members_agent == 1);
  /* NULL parents are not FK violations; missing parents are:
     messages 2 + tasks 2 + members 2. */
  CHECK(h.fk_violations == 6);
  CHECK(tc_db_health_total(&h) == 15);
  /* Read-only: a second audit sees exactly the same numbers. */
  tc_db_health h2;
  CHECK(tc_db_health_check(db, &h2) == TC_DB_HEALTH_OK);
  CHECK(memcmp(&h, &h2, sizeof h) == 0);
  sqlite3_close(db);

  /* Old database, no declared foreign keys: foreign_key_check
     is blind, the orphan joins are not. */
  sqlite3 *old = open_mem(
      "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT);"
      "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT);"
      "CREATE TABLE members(room_id INTEGER,agent_id INTEGER);"
      "CREATE TABLE tasks(id INTEGER PRIMARY KEY,room_id INTEGER,"
      " agent_id INTEGER,task TEXT);"
      "CREATE TABLE messages(id INTEGER PRIMARY KEY,room_id INTEGER,"
      " agent_id INTEGER,body TEXT);"
      "INSERT INTO messages(room_id,agent_id,body)"
      " VALUES(99,99,'ghost');");
  CHECK(old != NULL);
  CHECK(tc_db_health_check(old, &h) == TC_DB_HEALTH_OK);
  CHECK(h.fk_violations == 0);
  CHECK(h.orphan_messages_room == 1);
  CHECK(h.orphan_messages_agent == 1);
  CHECK(tc_db_health_total(&h) == 2);
  sqlite3_close(old);

  if (fails) { printf("db-health FAIL %d\n", fails); return 1; }
  printf("db-health-ok\n");
  return 0;
}
