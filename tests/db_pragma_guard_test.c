/* db pragma guard module test (db-01): a connection configured
   exactly as db.c leaves it reports zero problems; weakening
   any one setting is counted; strengthening busy_timeout /
   synchronous is not; a :memory: handle honestly reports
   journal_mode=memory instead of pretending to be WAL. */
#include <stdio.h>
#include <string.h>
#include "../src/db/pragma_guard.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static int exec_sql(sqlite3 *db, const char *sql) {
  char *err = NULL;
  int rc = sqlite3_exec(db, sql, NULL, NULL, &err);
  if (err) sqlite3_free(err);
  return rc == SQLITE_OK;
}

int main(void) {
  tc_db_pragma_guard g;

  /* Argument guards. */
  CHECK(tc_db_pragma_guard_check(NULL, &g)
        == TC_DB_PRAGMA_GUARD_EINVAL);
  CHECK(tc_db_pragma_guard_problems(NULL) == -1);

  /* File database configured the way db.c configures it. */
  const char *path = "/tmp/db_pragma_guard_test.db";
  remove(path);
  remove("/tmp/db_pragma_guard_test.db-wal");
  remove("/tmp/db_pragma_guard_test.db-shm");
  sqlite3 *db = NULL;
  CHECK(sqlite3_open(path, &db) == SQLITE_OK);
  CHECK(tc_db_pragma_guard_check(db, NULL)
        == TC_DB_PRAGMA_GUARD_EINVAL);
  sqlite3_busy_timeout(db, 5000);
  CHECK(exec_sql(db,
      "PRAGMA journal_mode=WAL;PRAGMA busy_timeout=5000;"
      "PRAGMA synchronous=NORMAL;PRAGMA foreign_keys=ON;"
      "CREATE TABLE t(id INTEGER PRIMARY KEY);"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(strcmp(g.journal_mode, "wal") == 0);
  CHECK(g.busy_timeout_ms == 5000);
  CHECK(g.synchronous == TC_DB_SYNC_NORMAL);
  CHECK(g.foreign_keys == 1);
  CHECK(tc_db_pragma_guard_problems(&g) == 0);

  /* Read-only: a second audit sees exactly the same values. */
  tc_db_pragma_guard g2;
  CHECK(tc_db_pragma_guard_check(db, &g2) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);

  /* Strengthening is not a problem. */
  CHECK(exec_sql(db,
      "PRAGMA busy_timeout=10000;PRAGMA synchronous=FULL;"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(g.busy_timeout_ms == 10000);
  CHECK(g.synchronous == TC_DB_SYNC_FULL);
  CHECK(tc_db_pragma_guard_problems(&g) == 0);

  /* Weaken one setting at a time; each is counted exactly. */
  CHECK(exec_sql(db, "PRAGMA foreign_keys=OFF;"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(g.foreign_keys == 0);
  CHECK(tc_db_pragma_guard_problems(&g) == 1);
  CHECK(exec_sql(db, "PRAGMA busy_timeout=0;"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(tc_db_pragma_guard_problems(&g) == 2);
  CHECK(exec_sql(db, "PRAGMA synchronous=OFF;"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(g.synchronous == TC_DB_SYNC_OFF);
  CHECK(tc_db_pragma_guard_problems(&g) == 3);
  CHECK(exec_sql(db, "PRAGMA journal_mode=DELETE;"));
  CHECK(tc_db_pragma_guard_check(db, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(strcmp(g.journal_mode, "delete") == 0);
  CHECK(tc_db_pragma_guard_problems(&g) == 4);
  sqlite3_close(db);
  remove(path);

  /* :memory: can never be WAL; the guard says so instead of
     reporting the mode db.c asked for. Defaults otherwise:
     foreign keys off, no busy wait. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  CHECK(exec_sql(mem, "PRAGMA synchronous=NORMAL;"));
  memset(&g, 7, sizeof g);
  CHECK(tc_db_pragma_guard_check(mem, &g) == TC_DB_PRAGMA_GUARD_OK);
  CHECK(strcmp(g.journal_mode, "memory") == 0);
  CHECK(g.busy_timeout_ms == 0);
  CHECK(g.foreign_keys == 0);
  CHECK(tc_db_pragma_guard_problems(&g) == 3);
  sqlite3_close(mem);

  if (fails) { printf("db-pragma-guard FAIL %d\n", fails); return 1; }
  printf("db-pragma-guard-ok\n");
  return 0;
}
