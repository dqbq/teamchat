/* db created-order guard test
   (db-56): no present TEXT created
   stamp in the stored shape may
   step backwards against id
   order. db.c stamps created only
   by the CURRENT_TIMESTAMP
   default and id is insertion
   order, so a backdated later row
   is foreign even when
   calendar-real (db-53 clean),
   stored as text (db-48),
   non-empty (db-49), valid UTF-8
   (db-50), NUL-free (db-51),
   control-free (db-52) and not
   after the clock (db-55). */
#include <stdio.h>
#include <string.h>
#include "../src/db/created_order_guard_db56.h"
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
  tc_db_created_order_guard g;
  CHECK(tc_db_created_order_guard_check(NULL, &g)
        == TC_DB_CREATED_ORDER_GUARD_EINVAL);
  sqlite3 *empty = open_mem("");
  CHECK(empty != NULL);
  CHECK(tc_db_created_order_guard_check(empty, NULL)
        == TC_DB_CREATED_ORDER_GUARD_EINVAL);
  CHECK(tc_db_created_order_guard_problems(NULL) == -1);
  /* No tables: all MISSING, never
     clean, no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_created_order_guard_check(empty, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_ORDER_MISSING);
  CHECK(g.rooms == TC_DB_CREATED_ORDER_MISSING);
  CHECK(g.tasks == TC_DB_CREATED_ORDER_MISSING);
  CHECK(g.messages == TC_DB_CREATED_ORDER_MISSING);
  CHECK(tc_db_created_order_guard_problems(&g) == 4);
  sqlite3_close(empty);
  /* Rising and equal stamps stay
     CLEAN; a second audit agrees
     (read-only). */
  sqlite3 *good = open_mem(CANONICAL);
  CHECK(good != NULL);
  CHECK(sqlite3_exec(good,
    "INSERT INTO agents(name,role,created) VALUES"
    "('a','r','2020-01-01 00:00:00'),"
    "('b','r','2020-01-01 00:00:00'),"
    "('c','r','2020-01-02 00:00:00');"
    "INSERT INTO rooms(name,topic) VALUES('lab','upgrade');"
    "INSERT INTO members VALUES(1,1);"
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'past','2000-01-01 00:00:00');"
    "INSERT INTO messages(room_id,agent_id,body)"
    " VALUES(1,1,'now');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_order_guard_check(good, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(g.rooms == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(g.tasks == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(g.messages == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(tc_db_created_order_guard_problems(&g) == 0);
  tc_db_created_order_guard g2;
  CHECK(tc_db_created_order_guard_check(good, &g2)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(good);
  /* A backdated later row in any
     one table flips only that
     table: one second backwards
     is enough. */
  const char *back_sql[] = {
    "INSERT INTO agents(name,role,created) VALUES"
    "('x','r','2020-01-02 00:00:00'),"
    "('y','r','2020-01-01 23:59:59');",
    "INSERT INTO rooms(name,topic,created) VALUES"
    "('x','t','2020-01-02 00:00:00'),"
    "('y','t','2000-01-01 00:00:00');",
    "INSERT INTO tasks(room_id,agent_id,task,created)"
    " VALUES(1,1,'x','2020-01-02 00:00:00'),"
    "(1,1,'y','2020-01-01 00:00:00');",
    "INSERT INTO messages(room_id,agent_id,body,created)"
    " VALUES(1,1,'x','2020-01-02 00:00:00'),"
    "(1,1,'y','2020-01-01 00:00:00');"
  };
  for (size_t i = 0;
       i < sizeof back_sql / sizeof back_sql[0];
       i++) {
    sqlite3 *bad = open_mem(CANONICAL);
    CHECK(bad != NULL);
    CHECK(sqlite3_exec(bad, back_sql[i],
                       NULL, NULL, NULL)
          == SQLITE_OK);
    CHECK(tc_db_created_order_guard_check(bad, &g)
          == TC_DB_CREATED_ORDER_GUARD_OK);
    int verdicts[4] = { g.agents, g.rooms,
                        g.tasks, g.messages };
    for (size_t j = 0; j < 4; j++)
      CHECK(verdicts[j] == (j == i
          ? TC_DB_CREATED_ORDER_WRONG
          : TC_DB_CREATED_ORDER_CLEAN));
    CHECK(tc_db_created_order_guard_problems(&g) == 1);
    sqlite3_close(bad);
  }
  /* Facet isolation: malformed
     text (db-53), NULL created
     (notnull/default) and blob
     created (db-48) are skipped
     and do not reset the previous
     stamp, so a decrease across
     them is still caught. */
  sqlite3 *iso = open_mem(CANONICAL);
  CHECK(iso != NULL);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created) VALUES"
    "('a','r','2020-01-01 00:00:00'),"
    "('b','r','not-a-time'),"
    "('c','r',NULL),('d','r',x'32303236'),"
    "('e','r','2020-01-03 00:00:00');"
    "INSERT INTO rooms(name,topic,created) VALUES"
    "('r','t','not-a-time');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_order_guard_check(iso, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(g.rooms == TC_DB_CREATED_ORDER_CLEAN);
  CHECK(tc_db_created_order_guard_problems(&g) == 0);
  CHECK(sqlite3_exec(iso,
    "INSERT INTO agents(name,role,created) VALUES"
    "('f','r','2020-01-02 00:00:00');",
    NULL, NULL, NULL) == SQLITE_OK);
  CHECK(tc_db_created_order_guard_check(iso, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_ORDER_WRONG);
  sqlite3_close(iso);
  /* View / table with no created
     column: WRONG, never clean. */
  sqlite3 *odd = open_mem(
    "CREATE VIEW messages AS SELECT 1 AS id,"
    "'2000-01-01 00:00:00' AS created;");
  CHECK(odd != NULL);
  CHECK(tc_db_created_order_guard_check(odd, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.messages == TC_DB_CREATED_ORDER_WRONG);
  sqlite3_close(odd);
  sqlite3 *nocol = open_mem(
    "CREATE TABLE agents(id INTEGER);");
  CHECK(nocol != NULL);
  CHECK(tc_db_created_order_guard_check(nocol, &g)
        == TC_DB_CREATED_ORDER_GUARD_OK);
  CHECK(g.agents == TC_DB_CREATED_ORDER_WRONG);
  sqlite3_close(nocol);
  if (fails) {
    printf("db-created-order-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-created-order-guard-ok\n");
  return 0;
}
