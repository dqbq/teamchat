/* db pk-desc guard module test
   (db-44): the members composite
   PRIMARY KEY may not carry a DESC
   key column, which db.c never
   declared. The DESC-index guard
   scopes only the three named
   indexes, the unique guard reads
   desc only on the name autoindex,
   the extra-index guard consumes
   the pk autoindex by key column
   names alone and the table guard
   reads pk slots only, so the desc
   flag on the origin-'pk' autoindex
   is the evidence only this guard
   reads. */
#include <stdio.h>
#include <string.h>
#include "../src/db/pk_desc_guard_db44.h"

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
    printf("schema error: %s\n",
           err ? err : "(none)");
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

static int verdict_of(const char *schema) {
  sqlite3 *db = open_mem(schema);
  CHECK(db != NULL);
  if (!db) return -99;
  tc_db_pk_desc_guard g;
  CHECK(tc_db_pk_desc_guard_check(db, &g)
        == TC_DB_PK_DESC_GUARD_OK);
  int v = g.members;
  long p = tc_db_pk_desc_guard_problems(&g);
  CHECK(p == (v == TC_DB_PK_DESC_CLEAN ? 0 : 1));
  sqlite3_close(db);
  return v;
}

int main(void) {
  tc_db_pk_desc_guard g;

  /* Argument guards. */
  CHECK(tc_db_pk_desc_guard_check(NULL, &g)
        == TC_DB_PK_DESC_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_pk_desc_guard_check(empty, NULL)
        == TC_DB_PK_DESC_GUARD_EINVAL);
  CHECK(tc_db_pk_desc_guard_problems(NULL) == -1);

  /* No members table at all: MISSING,
     not clean, and the pre-filled
     struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_pk_desc_guard_check(empty, &g)
        == TC_DB_PK_DESC_GUARD_OK);
  CHECK(g.members == TC_DB_PK_DESC_MISSING);
  CHECK(tc_db_pk_desc_guard_problems(&g) == 1);
  sqlite3_close(empty);

  /* Canonical ascending key exactly as
     db.c declares it (one spelled ASC
     explicitly): clean, and a second
     audit agrees exactly (read-only). */
  sqlite3 *good = open_mem(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id ASC,agent_id));"
    "CREATE INDEX idx_members_agent"
    " ON members(agent_id);");
  CHECK(good != NULL);
  CHECK(tc_db_pk_desc_guard_check(good, &g)
        == TC_DB_PK_DESC_GUARD_OK);
  CHECK(g.members == TC_DB_PK_DESC_CLEAN);
  CHECK(tc_db_pk_desc_guard_problems(&g) == 0);
  tc_db_pk_desc_guard g2;
  CHECK(tc_db_pk_desc_guard_check(good, &g2)
        == TC_DB_PK_DESC_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);

  /* Impostors the other guards pass:
     DESC on the first key, on the
     second, and on both. */
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id DESC,agent_id));")
    == TC_DB_PK_DESC_WRONG);
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id,agent_id DESC));")
    == TC_DB_PK_DESC_WRONG);
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id DESC,"
    "agent_id DESC));")
    == TC_DB_PK_DESC_WRONG);

  /* No primary key at all: MISSING,
     never clean on no evidence. */
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER);")
    == TC_DB_PK_DESC_MISSING);

  /* Facet isolation: an ascending pk
     on swapped columns, with a COLLATE
     key, beside a DESC named index and
     a DESC unique autoindex, is the
     table/extra-index/collate/DESC
     guards' fault, not this one's. */
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(agent_id,room_id));")
    == TC_DB_PK_DESC_CLEAN);
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id COLLATE NOCASE,"
    "agent_id));")
    == TC_DB_PK_DESC_CLEAN);
  CHECK(verdict_of(
    "CREATE TABLE members(room_id INTEGER,"
    "agent_id INTEGER,"
    "PRIMARY KEY(room_id,agent_id),"
    "UNIQUE(agent_id DESC));"
    "CREATE INDEX idx_members_agent"
    " ON members(agent_id DESC);")
    == TC_DB_PK_DESC_CLEAN);

  if (fails) {
    printf("db-pk-desc-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-pk-desc-guard-ok\n");
  return 0;
}
